/* instmenu_pkg.h: the packages the launcher found and the switches their settings.txt names (docs/PACKAGES.md),
 * host-testable.
 *
 * The launcher (installer/copie_scr.plain.sh) writes the list, one package a line, the fields between "|":
 *   id | on the stick (0/1) | installed (0/1) | builds | name | its HDD folder | its settings folder on the stick
 *   (empty: none) | its settings.txt (empty: none)
 * builds: "known" (any HmiMain build the menu has a profile for, instmenu_build.h) or profile names up to the first
 * " (": "B1107-501-1121A" is the profile "B1107-501-1121A (E60 LCI)", not "L5 B1107-501-1121A (Rolls-Royce)".
 *
 * settings.txt: one switch a line, the fields between "|" (spaces around them do not count), "#" a comment:
 *   file | kind | label | values | also | clears
 *   kind  on: ON while the file is there. off: OFF while it is there. pick: the file holds one of the values.
 *   values (pick): "0=LHD 1=RHD": what the file holds, then what the row shows. No file, or another word in it: the
 *         first. Each press writes the next.
 *   also  files that, on the CIC, count as the file being there, and go with it (CarPlay's autostart.run).
 *   clears files on the CIC that go with the file (autostart.retry).
 * A switch is read and written in the package's HDD folder while that is there (the package is on the CIC), and
 * mirrored in its settings folder on the stick, which the next install puts on the CIC (CarPlay: cpl_switches in
 * cpl/installer/cpl_install.sh). Not on the CIC: the stick's folder alone, which the first install takes. */
#ifndef INSTMENU_PKG_H
#define INSTMENU_PKG_H

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include "instmenu_cic.h"
#include "instmenu_text.h"

#define IM_MAX_PKGS 8
#define IM_MAX_SWITCHES 16
#define IM_SW_VALUES 6
#define IM_SW_FILES 3

typedef struct {
    char id[16], name[32], builds[160], hdd[64], set[96], settings[128];
    int on_stick, installed;
} im_pkg;

enum { IM_SW_ON = 0, IM_SW_OFF, IM_SW_PICK };

typedef struct {
    int pkg; /* its package: the index in the list */
    int kind;
    char file[32], label[24];
    int nvals, nalso, nclears;
    char val[IM_SW_VALUES][12], text[IM_SW_VALUES][12];
    char also[IM_SW_FILES][32], clears[IM_SW_FILES][32];
} im_switch;

/* s without the spaces, tabs and line ends around it (in place). */
static char *im_trim(char *s) {
    char *e;
    while (*s == ' ' || *s == '\t') s++;
    e = s + strlen(s);
    while (e > s && (e[-1] == ' ' || e[-1] == '\t' || e[-1] == '\r' || e[-1] == '\n')) *--e = 0;
    return s;
}

/* line cut at each sep (in place) into at most max fields, each trimmed. Returns how many; a line with more fields
 * gives max + 1. */
static int im_split(char *line, char sep, char **f, int max) {
    int n = 0;
    char *p = line;
    for (;;) {
        char *q = strchr(p, sep);
        if (q) *q = 0;
        if (n == max) return max + 1;
        f[n++] = im_trim(p);
        if (!q) return n;
        p = q + 1;
    }
}

/* s into d (n bytes): 0, or -1 when it does not fit. */
static int im_put(char *d, unsigned n, const char *s) {
    if (strlen(s) >= n) return -1;
    strcpy(d, s);
    return 0;
}

/* A file name a switch may have: letters, digits, "_", ".", "-", not starting with "."; nothing else (no "/"). */
static int im_file_name_ok(const char *s) {
    const char *p;
    if (!s[0] || s[0] == '.' || strlen(s) >= 32) return 0;
    for (p = s; *p; p++)
        if (!((*p >= 'a' && *p <= 'z') || (*p >= 'A' && *p <= 'Z') || (*p >= '0' && *p <= '9') || *p == '_' ||
              *p == '.' || *p == '-'))
            return 0;
    return 1;
}

/* ---- the launcher's list ---- */

/* One line of the list into p: 0, or -1 when it is not one. */
static int im_pkg_parse(char *line, im_pkg *p) {
    char *f[8];
    memset(p, 0, sizeof *p);
    if (im_split(line, '|', f, 8) != 8) return -1;
    if (!f[0][0] || !f[4][0] || (strcmp(f[1], "0") && strcmp(f[1], "1")) || (strcmp(f[2], "0") && strcmp(f[2], "1")))
        return -1;
    if (im_put(p->id, sizeof p->id, f[0]) || im_put(p->builds, sizeof p->builds, f[3]) ||
        im_put(p->name, sizeof p->name, f[4]) || im_put(p->hdd, sizeof p->hdd, f[5]) ||
        im_put(p->set, sizeof p->set, f[6]) || im_put(p->settings, sizeof p->settings, f[7]))
        return -1;
    p->on_stick = f[1][0] == '1';
    p->installed = f[2][0] == '1';
    return 0;
}

/* The launcher's list: how many packages went into out (at most max). Lines that are not one are logged. */
static int im_pkgs_read(const im_cic_env *env, const char *path, im_pkg *out, int max) {
    char line[512];
    int n = 0, no = 0;
    FILE *f = fopen(path, "r");
    if (!f) {
        im_cic_log(env, "packages: no list %s (errno %d)", path, errno);
        return 0;
    }
    while (fgets(line, sizeof line, f)) {
        char copy[512];
        no++;
        memcpy(copy, line, sizeof copy);
        if (!im_trim(line)[0]) continue;
        if (n == max) { im_cic_log(env, "packages: line %d: room for %d only, not used", no, max); continue; }
        if (im_pkg_parse(line, &out[n]) != 0) {
            im_cic_log(env, "packages: line %d not used: %s", no, im_trim(copy));
            continue;
        }
        im_cic_log(env, "package %s (%s): on the stick %d, installed %d, builds %s, settings %s", out[n].id,
                   out[n].name, out[n].on_stick, out[n].installed, out[n].builds,
                   out[n].settings[0] ? out[n].settings : "none");
        n++;
    }
    fclose(f);
    return n;
}

/* The package is for the running HmiMain, whose profile name is build (0: the menu has no profile for it). */
static int im_pkg_supported(const im_pkg *p, const char *build) {
    const char *cut, *w;
    size_t len;
    if (!build) return 0;
    if (!strcmp(p->builds, "known")) return 1;
    cut = strstr(build, " (");
    len = cut ? (size_t)(cut - build) : strlen(build);
    for (w = p->builds; *w;) {
        size_t k = strcspn(w, " ");
        if (k == len && !strncmp(w, build, len)) return 1;
        w += k;
        while (*w == ' ') w++;
    }
    return 0;
}

/* ---- settings.txt ---- */

/* The words of s (space-separated file names) into d: 0, or -1 when one is not a file name or there are too many. */
static int im_sw_files(char *s, char d[][32], int max, int *n) {
    char *w = strtok(s, " \t");
    *n = 0;
    for (; w; w = strtok(0, " \t")) {
        if (*n == max || !im_file_name_ok(w)) return -1;
        strcpy(d[(*n)++], w);
    }
    return 0;
}

/* One line of a settings.txt: 1 a switch (in sw), 0 a comment or an empty line, -1 not a switch. */
static int im_sw_parse(char *line, int pkg, im_switch *sw) {
    char *f[6], *w;
    int n, i;
    memset(sw, 0, sizeof *sw);
    sw->pkg = pkg;
    line = im_trim(line);
    if (!line[0] || line[0] == '#') return 0;
    n = im_split(line, '|', f, 6);
    if (n < 3 || n > 6) return -1;
    for (i = n; i < 6; i++) f[i] = (char *)"";
    if (!im_file_name_ok(f[0]) || im_put(sw->file, sizeof sw->file, f[0]) || !f[2][0] ||
        im_put(sw->label, sizeof sw->label, f[2]))
        return -1;
    if (!strcmp(f[1], "on")) sw->kind = IM_SW_ON;
    else if (!strcmp(f[1], "off")) sw->kind = IM_SW_OFF;
    else if (!strcmp(f[1], "pick")) sw->kind = IM_SW_PICK;
    else return -1;
    for (w = strtok(f[3], " \t"); w; w = strtok(0, " \t")) {
        char *eq = strchr(w, '=');
        if (!eq || eq == w || !eq[1] || sw->nvals == IM_SW_VALUES) return -1;
        *eq = 0;
        if (!im_file_name_ok(w) || im_put(sw->val[sw->nvals], sizeof sw->val[0], w) ||
            im_put(sw->text[sw->nvals], sizeof sw->text[0], eq + 1))
            return -1;
        sw->nvals++;
    }
    if ((sw->kind == IM_SW_PICK) != (sw->nvals >= 2) || (sw->kind != IM_SW_PICK && sw->nvals)) return -1;
    if (im_sw_files(f[4], sw->also, IM_SW_FILES, &sw->nalso) || im_sw_files(f[5], sw->clears, IM_SW_FILES, &sw->nclears))
        return -1;
    return 1;
}

/* The switches of one package's settings.txt (path; empty: none) into out: how many (at most max). Lines that are no
 * switch are logged and left out. */
static int im_switches_read(const im_cic_env *env, const char *path, int pkg, im_switch *out, int max) {
    char line[256];
    int n = 0, no = 0, r;
    FILE *f;
    if (!path || !path[0]) return 0;
    if (!(f = fopen(path, "r"))) {
        im_cic_log(env, "settings: cannot open %s (errno %d)", path, errno);
        return 0;
    }
    while (fgets(line, sizeof line, f)) {
        char copy[256];
        im_switch sw;
        no++;
        memcpy(copy, line, sizeof copy);
        if ((r = im_sw_parse(line, pkg, &sw)) == 0) continue;
        if (r < 0) { im_cic_log(env, "settings: %s line %d is no switch: %s", path, no, im_trim(copy)); continue; }
        if (n == max) { im_cic_log(env, "settings: %s line %d: room for %d switches only", path, no, max); continue; }
        out[n++] = sw;
    }
    fclose(f);
    return n;
}

/* ---- a switch's state, and changing it ---- */

static int im_dir_there(const char *d) {
    struct stat st;
    return d && d[0] && stat(d, &st) == 0 && S_ISDIR(st.st_mode);
}

static int im_sw_path(char *out, unsigned n, const char *dir, const char *file) {
    return dir && dir[0] && snprintf(out, n, "%s/%s", dir, file) < (int)n;
}

/* The first word of dir/file into w (n bytes); "" when there is none. */
static void im_sw_word(const char *dir, const char *file, char *w, unsigned n) {
    char path[256], buf[64];
    FILE *f;
    w[0] = 0;
    if (!im_sw_path(path, sizeof path, dir, file) || !(f = fopen(path, "r"))) return;
    if (fgets(buf, sizeof buf, f)) {
        char *s = im_trim(buf);
        s[strcspn(s, " \t")] = 0;
        if (strlen(s) < n) strcpy(w, s);
    }
    fclose(f);
}

/* The switch as dir has it (the package's HDD folder when on_cic, else the stick's): on, off: 1 the file there (on the
 * CIC an also file counts too), else 0; pick: the index of the value the file holds, 0 for none or another. */
static int im_sw_value(const im_switch *sw, const char *dir, int on_cic) {
    int i;
    if (sw->kind == IM_SW_PICK) {
        char w[16];
        im_sw_word(dir, sw->file, w, sizeof w);
        for (i = 0; i < sw->nvals; i++)
            if (!strcmp(w, sw->val[i])) return i;
        return 0;
    }
    if (im_file_there(dir, sw->file)) return 1;
    for (i = 0; on_cic && i < sw->nalso; i++)
        if (im_file_there(dir, sw->also[i])) return 1;
    return 0;
}

/* The row's text: "<label>: ON", "<label>: OFF", or "<label>: <the value's text>". */
static void im_sw_row(const im_switch *sw, int value, char *out, unsigned n) {
    if (sw->kind == IM_SW_PICK) snprintf(out, n, T_SW_PICK, sw->label, sw->text[value]);
    else snprintf(out, n, (value != 0) == (sw->kind == IM_SW_ON) ? T_SW_ON : T_SW_OFF, sw->label);
}

/* The folder's own name, for the screen: "/fs/usb0/CPLSET" -> "CPLSET". */
static const char *im_base(const char *path) {
    const char *s = strrchr(path, '/');
    return s ? s + 1 : path;
}

/* path's first bytes into old (n bytes): its length, or -1 when it is not there. */
static int im_sw_save(const char *path, char *old, int n) {
    int fd = open(path, O_RDONLY), r;
    if (fd < 0) return -1;
    r = read(fd, old, n - 1);
    close(fd);
    if (r < 0) r = 0;
    old[r] = 0;
    return r;
}

/* Turns the switch over (on, off: the file goes or comes; pick: the next value) in the package's HDD folder when
 * on_cic, mirrored in its settings folder on the stick; not on the CIC, on the stick alone. 0, or -1 with the error's
 * code and reason (*why is in a static buffer); what was changed on the CIC before a failure is put back. */
static int im_sw_toggle(const im_cic_env *env, const im_switch *sw, const im_pkg *p, int on_cic, const char **code,
                        const char **why) {
    static char wbuf[96];
    char cic[256], stick[256], extra[256];
    int i, there, stick_ok = p->set[0] != 0, had_cic = 0, had_also[IM_SW_FILES];
    const char *dir = on_cic ? p->hdd : p->set;

    *code = "instmenu.switch.write_failed";
    *why = "";
    if (!on_cic && !stick_ok) { *why = T_NOT_ON_CIC; return -1; }
    if ((on_cic && !im_sw_path(cic, sizeof cic, p->hdd, sw->file)) ||
        (stick_ok && !im_sw_path(stick, sizeof stick, p->set, sw->file))) {
        *why = T_PATH_TOO_LONG;
        return -1;
    }
    if (sw->kind == IM_SW_PICK) {
        char old[64];
        int next = (im_sw_value(sw, dir, on_cic) + 1) % sw->nvals, oldn = -1;
        char text[16];
        snprintf(text, sizeof text, "%s\n", sw->val[next]);
        if (on_cic) {
            oldn = im_sw_save(cic, old, sizeof old);
            if (im_cic_write_text(cic, text) != 0) {
                im_cic_log(env, "%s: write %s failed errno %d", sw->file, cic, errno);
                snprintf(wbuf, sizeof wbuf, T_WRITE_ON_CIC, sw->file);
                *why = wbuf;
                return -1;
            }
        }
        if (stick_ok && mkdir(p->set, 0777) != 0 && errno != EEXIST) {
            im_cic_log(env, "%s: mkdir %s failed errno %d", sw->file, p->set, errno);
            snprintf(wbuf, sizeof wbuf, T_NO_SET_DIR, im_base(p->set));
            *why = wbuf;
        } else if (stick_ok && im_cic_write_text(stick, text) != 0) {
            im_cic_log(env, "%s: write %s failed errno %d", sw->file, stick, errno);
            snprintf(wbuf, sizeof wbuf, T_WRITE_ON_STICK, sw->file);
            *why = wbuf;
        }
        if (*why[0]) {
            if (on_cic && (oldn >= 0 ? im_cic_write_text(cic, old) : unlink(cic)) != 0)
                im_cic_log(env, "%s: putting %s back failed errno %d", sw->file, cic, errno);
            return -1;
        }
        im_cic_log(env, "%s: %s (%s)%s", sw->file, sw->val[next], on_cic ? cic : stick,
                   on_cic ? (stick_ok ? ", and on the stick" : "") : ", the stick only (its install takes it)");
        *code = "";
        return 0;
    }
    there = im_sw_value(sw, dir, on_cic);
    if (there) { /* the file goes, with its also files on the CIC, then the stick's */
        *code = "instmenu.switch.remove_failed";
        if (on_cic) {
            had_cic = access(cic, F_OK) == 0;
            if (unlink(cic) != 0 && errno != ENOENT) {
                im_cic_log(env, "%s: unlink %s failed errno %d", sw->file, cic, errno);
                snprintf(wbuf, sizeof wbuf, T_REMOVE_ON_CIC, sw->file);
                *why = wbuf;
                return -1;
            }
            for (i = 0; i < sw->nalso; i++) {
                had_also[i] = 0;
                if (!im_sw_path(extra, sizeof extra, p->hdd, sw->also[i])) continue;
                had_also[i] = access(extra, F_OK) == 0;
                if (unlink(extra) != 0 && errno != ENOENT) {
                    im_cic_log(env, "%s: unlink %s failed errno %d", sw->file, extra, errno);
                    if (had_cic) im_cic_touch_file(cic);
                    snprintf(wbuf, sizeof wbuf, T_REMOVE_ON_CIC, sw->also[i]);
                    *why = wbuf;
                    return -1;
                }
            }
        }
        if (stick_ok && unlink(stick) != 0 && errno != ENOENT) {
            im_cic_log(env, "%s: unlink %s failed errno %d", sw->file, stick, errno);
            if (had_cic) im_cic_touch_file(cic);
            for (i = 0; on_cic && i < sw->nalso; i++)
                if (had_also[i] && im_sw_path(extra, sizeof extra, p->hdd, sw->also[i])) im_cic_touch_file(extra);
            snprintf(wbuf, sizeof wbuf, T_REMOVE_ON_STICK, sw->file);
            *why = wbuf;
            return -1;
        }
        for (i = 0; on_cic && i < sw->nclears; i++)
            if (im_sw_path(extra, sizeof extra, p->hdd, sw->clears[i]) && unlink(extra) != 0 && errno != ENOENT)
                im_cic_log(env, "%s: unlink %s failed errno %d", sw->file, extra, errno);
    } else { /* the file comes: on the CIC, then on the stick */
        if (on_cic && im_cic_touch_file(cic) != 0) {
            im_cic_log(env, "%s: create %s failed errno %d", sw->file, cic, errno);
            snprintf(wbuf, sizeof wbuf, T_CREATE_ON_CIC, sw->file);
            *why = wbuf;
            return -1;
        }
        if (stick_ok && mkdir(p->set, 0777) != 0 && errno != EEXIST) {
            im_cic_log(env, "%s: mkdir %s failed errno %d", sw->file, p->set, errno);
            if (on_cic) unlink(cic);
            snprintf(wbuf, sizeof wbuf, T_NO_SET_DIR, im_base(p->set));
            *why = wbuf;
            return -1;
        }
        if (stick_ok && im_cic_touch_file(stick) != 0) {
            im_cic_log(env, "%s: create %s failed errno %d", sw->file, stick, errno);
            if (on_cic) unlink(cic);
            snprintf(wbuf, sizeof wbuf, T_CREATE_ON_STICK, sw->file);
            *why = wbuf;
            return -1;
        }
    }
    im_cic_log(env, "%s: %s (%s)%s", sw->file, there ? "removed" : "created", on_cic ? cic : stick,
               on_cic ? (stick_ok ? ", and on the stick" : "") : ", the stick only (its install takes it)");
    *code = "";
    return 0;
}

#endif
