/* What loglevel.txt and logsize.txt (cpl_paths.h) mean. Plain C, also for gcc 3.3.5 C++: no file I/O, no libc. */
#ifndef CPL_LOG_CFG_H
#define CPL_LOG_CFG_H

/* All logs together, in MB, when logsize.txt says nothing else. */
#define CPL_LOG_MB 5

/* The logs that share the limit. */
enum { CPL_LOG_CICPLAY, CPL_LOG_PLUGIN, CPL_LOG_LIVE, CPL_LOG_AUXSRC, CPL_LOG_FILES };

/* loglevel.txt: 1 when it begins with "debug", else 0 (Info). */
static __inline__ int cpl_log_debug_of(const char *t, int n)
{
    static const char kWord[] = "debug";
    int i = 0, k;
    while (i < n && (t[i] == ' ' || t[i] == '\t'))
        ++i;
    for (k = 0; k < 5; ++k)
        if (i + k >= n || (t[i + k] | 0x20) != kWord[k])
            return 0;
    return 1;
}

/* The limits there are, in the order a press on the Advanced page goes through them. */
static __inline__ int cpl_log_mb_next(int mb)
{
    return mb < 5 ? 5 : mb < 10 ? 10 : mb < 20 ? 20 : 1;
}

/* logsize.txt: 1, 5, 10 or 20; CPL_LOG_MB for anything else. */
static __inline__ int cpl_log_mb_of(const char *t, int n)
{
    int i = 0, v = 0;
    while (i < n && (t[i] == ' ' || t[i] == '\t'))
        ++i;
    for (; i < n && t[i] >= '0' && t[i] <= '9' && v < 1000; ++i)
        v = v * 10 + (t[i] - '0');
    return v == 1 || v == 5 || v == 10 || v == 20 ? v : CPL_LOG_MB;
}

/* The bytes one file of a log may have, with mb MB for all of them. Every log is two files (common/log_file.h): in 64ths
 * of the limit 2 * (16 + 8 + 7 + 1). */
static __inline__ unsigned long cpl_log_max(int mb, int which)
{
    static const unsigned char kShare[CPL_LOG_FILES] = {16, 8, 7, 1};
    return (unsigned long)mb * 16384ul * kShare[which];
}

#endif
