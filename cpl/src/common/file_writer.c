/* file_writer.h. The thread polls every 20 ms (no signal per line: a wake-up per log line would
 * cost more than the line). One producer lock, held only for the copy. */
#include "file_writer.h"
#include "log_file.h"

#include <errno.h>
#include <fcntl.h>
#include <pthread.h>
#include <sched.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/uio.h>
#include <time.h>
#include <unistd.h>

#define POLL_NS 20000000L
#define CHUNK 16384u
#define LOOK_US 1000000u                 /* how often the thread looks whether path is still its file */

struct cp_fw {
    char path[128];
    int fd;                        /* writer thread only, as the three below; -1: not open */
    size_t size;                   /* of the file */
    int line_start;                /* what was written ends with a whole line */
    unsigned long long look_at;    /* when to look again */
    volatile size_t max;
    pthread_t thread;
    pthread_mutex_t lock;          /* head, stats */
    char *buf;
    size_t cap;
    volatile size_t head, tail;    /* bytes put / written, both only grow */
    volatile int quit;
    struct cp_fw_stats st;
};

static unsigned long long now_us(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (unsigned long long)t.tv_sec * 1000000u + (unsigned long long)t.tv_nsec / 1000u;
}

static int is_path(struct cp_fw *w)
{
    struct stat a, b;
    return fstat(w->fd, &a) == 0 && stat(w->path, &b) == 0 && a.st_dev == b.st_dev && a.st_ino == b.st_ino;
}

/* Writer thread only: fd is path, open, with room for n bytes. 0, or -1: it cannot be opened now. */
static int file_ready(struct cp_fw *w, size_t n)
{
    unsigned long long now = now_us();
    if (now >= w->look_at) {
        w->look_at = now + LOOK_US;
        if (w->fd >= 0 && !is_path(w)) {
            close(w->fd);
            w->fd = -1;
        }
        if (w->fd < 0) {
            w->fd = open(w->path, O_WRONLY | O_CREAT | O_APPEND, 0644);
            w->line_start = 1;
            if (w->fd < 0)
                w->st.err = errno;
        }
        if (w->fd >= 0)
            w->size = log_file_size(w->fd);   /* others append to it too (cpl_log.c, CPPlugin) */
    }
    if (w->fd < 0)
        return -1;
    if (w->line_start && log_file_full(w->size, n, w->max)) {
        log_file_turn(w->fd, w->path);
        w->size = log_file_size(w->fd);
    }
    return 0;
}

/* Writer thread only. */
static void drain(struct cp_fw *w)
{
    for (;;) {
        size_t n, o, done = 0;
        int err = 0;
        unsigned long long t0;
        pthread_mutex_lock(&w->lock);
        n = w->head - w->tail;
        pthread_mutex_unlock(&w->lock);
        if (!n)
            return;
        o = w->tail % w->cap;
        if (n > w->cap - o)
            n = w->cap - o;
        if (n > CHUNK)
            n = CHUNK;
        n = log_file_piece(w->buf + o, n, w->line_start);
        t0 = now_us();
        if (file_ready(w, n) == 0) {
            while (done < n) {
                ssize_t k = write(w->fd, w->buf + o + done, n - done);
                if (k > 0)
                    done += (size_t)k;
                else if (k == 0 || errno != EINTR) {
                    err = k ? errno : ENOSPC;
                    close(w->fd);          /* tried again at the next look; until then lines are dropped */
                    w->fd = -1;
                    break;
                }
            }
            w->size += done;
        }
        w->line_start = w->buf[o + n - 1] == '\n';
        t0 = now_us() - t0;
        pthread_mutex_lock(&w->lock);
        if (t0 > w->st.write_max_us)
            w->st.write_max_us = (unsigned)t0;
        if (err)
            w->st.err = err;
        w->tail += n;
        pthread_mutex_unlock(&w->lock);
    }
}

static void *writer_main(void *arg)
{
    struct cp_fw *w = arg;
    struct timespec t = {0, POLL_NS};
    while (!w->quit) {
        drain(w);
        nanosleep(&t, NULL);
    }
    drain(w);
    return NULL;
}

struct cp_fw *cp_fw_open(const char *path, size_t max, size_t cap, int prio)
{
    struct cp_fw *w = calloc(1, sizeof(*w));
    pthread_attr_t a;
    struct sched_param sp;
    int rc = -1;
    if (!w || strlen(path) >= sizeof(w->path) || !cap || !(w->buf = malloc(cap))) {
        free(w);
        return NULL;
    }
    strcpy(w->path, path);
    w->fd = -1;
    w->line_start = 1;
    w->max = max;
    w->cap = cap;
    pthread_mutex_init(&w->lock, NULL);
    if (prio > 0) {
        memset(&sp, 0, sizeof(sp));
        sp.sched_priority = prio;
        pthread_attr_init(&a);
        pthread_attr_setinheritsched(&a, PTHREAD_EXPLICIT_SCHED);
        pthread_attr_setschedpolicy(&a, SCHED_RR);
        pthread_attr_setschedparam(&a, &sp);
        rc = pthread_create(&w->thread, &a, writer_main, w);
        pthread_attr_destroy(&a);
    }
    if (rc)
        rc = pthread_create(&w->thread, NULL, writer_main, w);
    if (rc) {
        pthread_mutex_destroy(&w->lock);
        free(w->buf);
        free(w);
        return NULL;
    }
    return w;
}

int cp_fw_put(struct cp_fw *w, const struct iovec *iov, int k)
{
    size_t total = 0, at;
    int i, rc = -1;
    for (i = 0; i < k; i++)
        total += iov[i].iov_len;
    pthread_mutex_lock(&w->lock);
    if (total > w->cap - (w->head - w->tail)) {
        w->st.refused++;
    } else {
        at = w->head;
        for (i = 0; i < k; i++) {
            const char *p = iov[i].iov_base;
            size_t o = at % w->cap, n = iov[i].iov_len, m = w->cap - o < n ? w->cap - o : n;
            memcpy(w->buf + o, p, m);
            memcpy(w->buf, p + m, n - m);
            at += n;
        }
        w->head = at;
        if (w->head - w->tail > w->st.fill_max)
            w->st.fill_max = w->head - w->tail;
        rc = 0;
    }
    pthread_mutex_unlock(&w->lock);
    return rc;
}

void cp_fw_flush(struct cp_fw *w)
{
    struct timespec t = {0, 1000000L};
    size_t until;
    pthread_mutex_lock(&w->lock);
    until = w->head;
    pthread_mutex_unlock(&w->lock);
    for (;;) {
        int done;
        pthread_mutex_lock(&w->lock);
        done = w->tail >= until;
        pthread_mutex_unlock(&w->lock);
        if (done)
            return;
        nanosleep(&t, NULL);
    }
}

void cp_fw_set_max(struct cp_fw *w, size_t max)
{
    w->max = max;
}

void cp_fw_close(struct cp_fw *w)
{
    if (!w)
        return;
    w->quit = 1;
    pthread_join(w->thread, NULL);
    if (w->fd >= 0)
        close(w->fd);
    pthread_mutex_destroy(&w->lock);
    free(w->buf);
    free(w);
}

void cp_fw_get_stats(struct cp_fw *w, struct cp_fw_stats *s, int reset)
{
    pthread_mutex_lock(&w->lock);
    *s = w->st;
    if (reset) {
        w->st.refused = 0;
        w->st.write_max_us = 0;
        w->st.fill_max = 0;
    }
    pthread_mutex_unlock(&w->lock);
}
