#include "cpl_log.h"

#include <fcntl.h>
#include <pthread.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/uio.h>
#include <time.h>
#include <unistd.h>

#include "cp_log.h"
#include "cpl_log_cfg.h"
#include "cpl_paths.h"
#include "file_writer.h"
#include "log_file.h"

#define CICPLAY_LOG CPL_LOGDIR "/cicplay.log"
#define PLUGIN_LOG CPL_LOGDIR "/plugin.log"
#define CICPLAY_BUF (256u << 10)
#define PLUGIN_BUF (64u << 10)
#define LOG_PRIO 10                    /* below the receive threads (11) */

static volatile int g_debug, g_mb = CPL_LOG_MB;
static struct cp_fw *volatile g_log;       /* both stay open while HmiMain runs */
static struct cp_fw *volatile g_plugin;
static pthread_mutex_t g_plugin_lock = PTHREAD_MUTEX_INITIALIZER;

int cpl_log_debugging(void) { return g_debug; }
unsigned long cpl_log_limit(int which) { return cpl_log_max(g_mb, which); }

/* One line (k pieces) into w's buffer. Lines that do not fit are counted in *lost (the caller's lock covers it), and the
 * count is logged once there is room. */
static void put_line(struct cp_fw *w, const struct iovec *iov, int k, unsigned long *lost)
{
    if (*lost) {
        char t[80];
        struct iovec v;
        v.iov_base = t;
        v.iov_len = (size_t)snprintf(t, sizeof(t), "(%lu log lines lost: the disk was too slow)\n", *lost);
        if (cp_fw_put(w, &v, 1) == 0)
            *lost = 0;
    }
    if (cp_fw_put(w, iov, k))
        ++*lost;
}

/* ---------------- cicplay.log ---------------- */
/* Called with cp_log's lock held: the line only goes into the buffer of the log's writer thread
 * (file_writer.h), never to the disk from here, so periodic slow flash/HDD writes (tens to
 * hundreds of ms) cannot stall lwIP, audio, or other threads waiting on the log lock. */
static void sink_file(const char *line)
{
    static unsigned long lost;
    struct iovec iov[2];
    if (!g_log && !(g_log = cp_fw_open(CICPLAY_LOG, cpl_log_limit(CPL_LOG_CICPLAY), CICPLAY_BUF, LOG_PRIO)))
        return;
    iov[0].iov_base = (void *)line;
    iov[0].iov_len = strlen(line);
    iov[1].iov_base = "\n";
    iov[1].iov_len = 1;
    put_line(g_log, iov, 2, &lost);
}
static void sink_drop(const char *line) { (void)line; }

static int setting(const char *path, int (*of)(const char *, int))
{
    char t[16];
    int fd = open(path, O_RDONLY), n = fd < 0 ? 0 : (int)read(fd, t, sizeof(t));
    if (fd >= 0)
        close(fd);
    return of(t, n < 0 ? 0 : n);
}

void cpl_log_settings(void)
{
    g_debug = setting(CPL_LOGLEVEL_TXT, cpl_log_debug_of);
    g_mb = setting(CPL_LOGSIZE_TXT, cpl_log_mb_of);
    if (g_log)
        cp_fw_set_max(g_log, cpl_log_limit(CPL_LOG_CICPLAY));
    if (g_plugin)
        cp_fw_set_max(g_plugin, cpl_log_limit(CPL_LOG_PLUGIN));
    if (cp_log_sink == sink_file)
        cp_log_threshold = g_debug ? CP_LOG_DEBUG : CP_LOG_INFO;
}

void cpl_log_setup(void)
{
    if (access(CPL_LOGS_ON, F_OK) == 0) {
        mkdir(CPL_LOGDIR, 0755);
        cp_log_sink = sink_file;
        cpl_log_settings();
    } else {
        /* Logs off: no line is formatted (cp_log returns at once) and the hot paths skip the
         * statistics that only feed log lines (CP_LOG_ON). The plugin's status and page do
         * not go through cp_log. The sink stays as a guard: never stderr. */
        cp_log_sink = sink_drop;
        cp_log_threshold = CP_LOG_OFF;
    }
}

/* ---------------- plugin.log ---------------- */
static void line_now(const struct iovec *iov, int k, size_t len)
{
    int fd = open(PLUGIN_LOG, O_WRONLY | O_CREAT | O_APPEND, 0644);
    if (fd < 0)
        return;
    if (log_file_full(log_file_size(fd), len, cpl_log_limit(CPL_LOG_PLUGIN)))
        log_file_turn(fd, PLUGIN_LOG);
    (void)!writev(fd, iov, k);
    close(fd);
}

void cicplay_log_line(const char *line)
{
    static unsigned long lost;
    struct timespec now;
    struct iovec iov[3];
    char t[24];
    /* monotonic ms first so display steps can be lined up with cicaalive's log,
     * which counts from its spawn (logged as "cicaalive pid") */
    clock_gettime(CLOCK_MONOTONIC, &now);
    iov[0].iov_base = t;
    iov[0].iov_len = (size_t)snprintf(t, sizeof(t), "%ld ", now.tv_sec * 1000L + now.tv_nsec / 1000000L);
    iov[1].iov_base = (void *)line;
    iov[1].iov_len = strlen(line);
    iov[2].iov_base = "\n";
    iov[2].iov_len = 1;
    pthread_mutex_lock(&g_plugin_lock);
    if (g_debug)
        line_now(iov, 3, iov[0].iov_len + iov[1].iov_len + 1);
    else if (g_plugin || (g_plugin = cp_fw_open(PLUGIN_LOG, cpl_log_limit(CPL_LOG_PLUGIN), PLUGIN_BUF, LOG_PRIO)))
        put_line(g_plugin, iov, 3, &lost);
    pthread_mutex_unlock(&g_plugin_lock);
}
