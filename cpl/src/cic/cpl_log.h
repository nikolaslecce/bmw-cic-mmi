/* libcicplay's logs: cicplay.log (cp_log's lines) and plugin.log (the plugin's), only while CPL_LOGS_ON exists, at the
 * level and within the size of CPL_LOGLEVEL_TXT and CPL_LOGSIZE_TXT (cpl_log_cfg.h). */
#ifndef CPL_LOG_H
#define CPL_LOG_H

#ifdef __cplusplus
extern "C" {
#endif

/* At each Connect: cp_log's lines to cicplay.log, or nowhere (never stderr: libcarplay runs inside HmiMain). */
void cpl_log_setup(void);
/* Reads the level and the size again; they count at once. */
void cpl_log_settings(void);
/* 1 Debugging, 0 Info. */
int cpl_log_debugging(void);
/* The bytes one file of log which (CPL_LOG_*) may have. */
unsigned long cpl_log_limit(int which);
/* One line for plugin.log, with the time before it. The caller looks whether logging is on. Any thread. In Info it only
 * goes into the writer thread's buffer, so the HMI thread never waits for the disk; in Debugging it is written before
 * this returns, so the last line before a crash is there. Also an optional export for CPPlugin.so. */
void cicplay_log_line(const char *line);

#ifdef __cplusplus
}
#endif

#endif
