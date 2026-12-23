/* A file written by a thread of its own: cp_fw_put copies the bytes into a buffer and returns, so
 * the caller never waits for the file system. On the CIC, periodic HDD writes can stall for
 * tens to hundreds of milliseconds; offloading the logs keeps HmiMain's HMI thread, the receive
 * threads and media locks from blocking on disk I/O. */
#ifndef CP_FILE_WRITER_H
#define CP_FILE_WRITER_H

#include <stddef.h>

struct iovec;
struct cp_fw;

/* Appends to path, which the writer thread opens (again, within a second or two, when the install stick has moved it
 * away or a write failed). max: bytes path may have; then it becomes path.old and a new one begins (log_file.h), so the
 * two hold at most 2 * max; 0: no limit. cap: buffer bytes. prio: the writer thread's priority, 0 or refused = the
 * caller's. NULL if there is no memory or no thread. */
struct cp_fw *cp_fw_open(const char *path, size_t max, size_t cap, int prio);
/* Another max, from the next write on. Any thread. */
void cp_fw_set_max(struct cp_fw *w, size_t max);
/* All of the k pieces (whole lines) or nothing. 0, or -1: no room now (counted). Never waits for the disk; what cannot be
 * written is dropped (*err of cp_fw_stats). Any thread. */
int cp_fw_put(struct cp_fw *w, const struct iovec *iov, int k);
/* Waits until everything put so far is written (or dropped). */
void cp_fw_flush(struct cp_fw *w);
/* Writes what is left, ends the thread, closes the file. NULL is allowed. */
void cp_fw_close(struct cp_fw *w);
struct cp_fw_stats {
    unsigned long refused;         /* cp_fw_put calls without room */
    unsigned write_max_us;         /* longest write() */
    size_t fill_max;               /* most bytes waiting */
    int err;                       /* errno of the last open or write that failed, 0 = none */
};
/* Since the last call with reset set. */
void cp_fw_get_stats(struct cp_fw *w, struct cp_fw_stats *s, int reset);

#endif
