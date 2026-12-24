/* instmenu_cic.h: what instmenu reads and writes on the CIC, host-testable.
 *
 * - Whether the CIC supports the plugins: BMW's own /opt/bin/codingtool reads REMOTE_HMI (HmiMain loads plugins only
 *   with it aktiv). Read only: nothing here writes the coding.
 * - The small file helpers the packages' switches use (instmenu_pkg.h). */
#ifndef INSTMENU_CIC_H
#define INSTMENU_CIC_H

#include <errno.h>
#include <fcntl.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include "instmenu_text.h"

typedef struct {
    const char *codingtool_path; /* e.g. "/opt/bin/codingtool" */
    FILE *(*popen_fn)(const char *cmd, const char *mode);
    int (*pclose_fn)(FILE *f);
    void (*log_fn)(void *ctx, const char *msg);
    void *ctx;
} im_cic_env;

static void im_cic_log(const im_cic_env *env, const char *fmt, ...) {
    char buf[256];
    va_list ap;
    if (!env || !env->log_fn) return;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    env->log_fn(env->ctx, buf);
}

/* ---- REMOTE_HMI, as codingtool reads it ---- */

enum { IM_SUPPORT_UNKNOWN = -1, IM_SUPPORT_NO = 0, IM_SUPPORT_YES = 1 };

/* IM_SUPPORT_YES when codingtool reads REMOTE_HMI aktiv, IM_SUPPORT_NO when it reads another value, IM_SUPPORT_UNKNOWN
 * when there is no codingtool or its answer is not the one line it prints ("codingtool set  gHMI fREMOTE_HMI vAKTIV
 * # 0x1"). */
static int im_remote_hmi_support(const im_cic_env *env) {
    char cmd[300], line[160], first[160], value[64], code[32], extra;
    FILE *p;
    int lines = 0, rc;
    if (!env->codingtool_path || !env->popen_fn || !env->pclose_fn) return IM_SUPPORT_UNKNOWN;
    if (access(env->codingtool_path, X_OK) != 0) {
        im_cic_log(env, "support: no codingtool at %s (errno %d)", env->codingtool_path, errno);
        return IM_SUPPORT_UNKNOWN;
    }
    if (snprintf(cmd, sizeof cmd, "%s get gHMI fREMOTE_HMI", env->codingtool_path) >= (int)sizeof cmd)
        return IM_SUPPORT_UNKNOWN;
    if (!(p = env->popen_fn(cmd, "r"))) {
        im_cic_log(env, "support: codingtool popen errno %d", errno);
        return IM_SUPPORT_UNKNOWN;
    }
    first[0] = 0;
    while (fgets(line, sizeof line, p)) {
        line[strcspn(line, "\r\n")] = 0;
        if (!line[0]) continue;
        if (!lines++) memcpy(first, line, sizeof first);
        im_cic_log(env, "support: codingtool: %s", line);
    }
    rc = env->pclose_fn(p);
    if (rc != 0) {
        im_cic_log(env, "support: codingtool exit %d", rc);
        return IM_SUPPORT_UNKNOWN;
    }
    if (lines != 1 || sscanf(first, " codingtool set gHMI fREMOTE_HMI %63s # %31s %c", value, code, &extra) != 2) {
        im_cic_log(env, "support: codingtool gave %d lines, not one REMOTE_HMI value", lines);
        return IM_SUPPORT_UNKNOWN;
    }
    return strcmp(value, "vAKTIV") ? IM_SUPPORT_NO : IM_SUPPORT_YES;
}

/* The text after the version on the main menu. */
static const char *im_support_text(int support) {
    return support == IM_SUPPORT_YES ? T_SUPPORT_YES : support == IM_SUPPORT_NO ? T_SUPPORT_NO : T_SUPPORT_UNKNOWN;
}

/* ---- files ---- */

/* dir/name is there. */
static int im_file_there(const char *dir, const char *name) {
    char path[256];
    return dir && dir[0] && snprintf(path, sizeof path, "%s/%s", dir, name) < (int)sizeof path &&
           access(path, F_OK) == 0;
}

/* path there, empty, on the disk. 0, or -1 (errno). */
static int im_cic_touch_file(const char *path) {
    int fd = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    int ok;
    if (fd < 0) return -1;
    ok = (fsync(fd) == 0);
    if (close(fd) != 0 || !ok) return -1;
    return 0;
}

/* path holds exactly text, on the disk. 0, or -1 (errno). */
static int im_cic_write_text(const char *path, const char *text) {
    int fd = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    size_t len = strlen(text);
    int ok;
    if (fd < 0) return -1;
    ok = write(fd, text, len) == (ssize_t)len && fsync(fd) == 0;
    if (close(fd) != 0 || !ok) return -1;
    return 0;
}

#endif
