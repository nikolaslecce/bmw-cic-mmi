/* A log file kept within a size, as two files: path, and path.old, what path held when it was last full. Shared by
 * libcicplay's writer thread (file_writer.c), its lines written at once (cic/cpl_log.c), cicaalive and auxsrc. */
#ifndef CP_LOG_FILE_H
#define CP_LOG_FILE_H

#include <fcntl.h>
#include <stdio.h>
#include <sys/stat.h>
#include <unistd.h>

/* Left free when a file is full: a line that began in it still ends in it. */
#define LOG_FILE_ROOM 2048ul

static __inline__ unsigned long log_file_size(int fd)
{
    struct stat st;
    return fstat(fd, &st) == 0 && st.st_size > 0 ? (unsigned long)st.st_size : 0;
}

/* 1: a file of size bytes is full before n more (max 0: no limit). An empty one never is. */
static __inline__ int log_file_full(unsigned long size, unsigned long n, unsigned long max)
{
    return max && size && size + n + LOG_FILE_ROOM > max;
}

/* path becomes path.old (the one before it goes) and fd, open on path for appending, a new empty path. If it cannot be
 * renamed it is emptied, so the limit holds. */
static __inline__ void log_file_turn(int fd, const char *path)
{
    char old[160];
    int n = snprintf(old, sizeof(old), "%s.old", path);
    if (n < 0 || n >= (int)sizeof(old) || rename(path, old) != 0) {
        (void)!ftruncate(fd, 0);
        return;
    }
    n = open(path, O_WRONLY | O_CREAT | O_APPEND, 0644);
    if (n < 0)
        return;       /* fd goes on in path.old */
    dup2(n, fd);
    close(n);
}

/* How many of the n bytes at b to write in one go, so that a file ends with a whole line: up to the last line end, or,
 * from the middle of a line (line_start 0), only to that line's end. */
static __inline__ unsigned long log_file_piece(const char *b, unsigned long n, int line_start)
{
    unsigned long i;
    if (!line_start) {
        for (i = 0; i < n; i++)
            if (b[i] == '\n')
                return i + 1;
        return n;
    }
    for (i = n; i > 0; i--)
        if (b[i - 1] == '\n')
            return i;
    return n;
}

#endif
