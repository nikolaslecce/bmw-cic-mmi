/* Host test of instmenu_pkg.h: the launcher's list, settings.txt (CarPlay's own) and turning switches over in a
 * folder standing in for the CIC's and one for the stick's. Run by test/run.sh: pkg_test REPO TMPDIR. */
#define IM_VERSION "test"
#include "instmenu_pkg.h"
#include <stdlib.h>

static int g_fail, g_n;
#define CHECK(c)                                                                                   \
    do {                                                                                           \
        g_n++;                                                                                     \
        if (!(c)) { g_fail++; fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #c); }     \
    } while (0)

static void quiet(void *ctx, const char *msg) { (void)ctx; (void)msg; }
static im_cic_env g_env = {0, 0, 0, quiet, 0};
static char g_tmp[200];

static void put(const char *path, const char *text) {
    FILE *f = fopen(path, "w");
    if (!f) { perror(path); exit(2); }
    fputs(text, f);
    fclose(f);
}
static int there(const char *dir, const char *name) { return im_file_there(dir, name); }
static void word(const char *dir, const char *name, char *w) { im_sw_word(dir, name, w, 16); }
static const char *row(const im_switch *sw, const char *dir, int on_cic) {
    static char r[48];
    im_sw_row(sw, im_sw_value(sw, dir, on_cic), r, sizeof r);
    return r;
}

static void test_list(void) {
    char path[256];
    im_pkg p[IM_MAX_PKGS];
    int n;
    snprintf(path, sizeof path, "%s/inst_pkgs", g_tmp);
    put(path, "cpl|1|1|known|CarPlay|/mnt/hbdebug/cpl|/fs/usb0/CPLSET|/fs/usb0/CPL/settings.txt\n"
              "aa|1|0|9283417A B1107-501-1121A|Android Auto|/mnt/hbdebug/aap||\r\n"
              "\n"
              "bad|1|1|known\n"
              "bad|2|1|known|X|/mnt/hbdebug/x||\n"
              "|1|1|known|X|/mnt/hbdebug/x||\n"
              "too|1|1|known|X|/mnt/hbdebug/x|||extra\n"
              "perf|0|1|B1107-501-1121A|Performance|/mnt/hbdebug/perf|/fs/usb0/PERFSET|\n");
    n = im_pkgs_read(&g_env, path, p, IM_MAX_PKGS);
    CHECK(n == 3);
    CHECK(!strcmp(p[0].id, "cpl") && p[0].on_stick && p[0].installed && !strcmp(p[0].set, "/fs/usb0/CPLSET"));
    CHECK(!strcmp(p[0].settings, "/fs/usb0/CPL/settings.txt"));
    CHECK(!strcmp(p[1].name, "Android Auto") && !p[1].installed && !p[1].set[0] && !p[1].settings[0]);
    CHECK(!strcmp(p[2].id, "perf") && !p[2].on_stick && p[2].installed);
    CHECK(im_pkgs_read(&g_env, path, p, 1) == 1);
    snprintf(path, sizeof path, "%s/no_such_list", g_tmp);
    CHECK(im_pkgs_read(&g_env, path, p, IM_MAX_PKGS) == 0);
}

static void test_builds(void) {
    im_pkg p;
    memset(&p, 0, sizeof p);
    strcpy(p.builds, "known");
    CHECK(im_pkg_supported(&p, "B1009-500-1019C (US E9x, Build 91)"));
    CHECK(!im_pkg_supported(&p, 0));
    strcpy(p.builds, "9283417A B1107-501-1121A");
    CHECK(im_pkg_supported(&p, "B1107-501-1121A (E60 LCI)"));
    CHECK(im_pkg_supported(&p, "9283417A (E9x)"));
    CHECK(!im_pkg_supported(&p, "L5 B1107-501-1121A (Rolls-Royce)"));
    CHECK(!im_pkg_supported(&p, "B1107-501-1121 (cut)"));
    CHECK(!im_pkg_supported(&p, "B1107-501-1123S (F30 Rev 76617)"));
    strcpy(p.builds, "B1107-501-1121A");
    CHECK(im_pkg_supported(&p, "B1107-501-1121A"));
}

/* CarPlay's settings.txt as the stick has it */
static int carplay_switches(const char *repo, im_switch *sw) {
    char path[256];
    snprintf(path, sizeof path, "%s/cpl/installer/settings.txt", repo);
    return im_switches_read(&g_env, path, 0, sw, IM_MAX_SWITCHES);
}

static void test_parse(const char *repo) {
    im_switch sw[IM_MAX_SWITCHES], one;
    char path[256];
    char l1[] = "x.on | maybe | X", l2[] = "x.on | on |", l3[] = "../x | on | X", l4[] = "d.txt | pick | D | 0=A",
         l5[] = "x.on | on | X | 0=A 1=B", l6[] = "x.on | on | X | | a/b", l7[] = "  # c", l8[] = "a|on|A|||b c",
         l9[] = "a|b|c|d|e|f|g", l10[] = "d.txt|pick|D|0=A =B";
    int n = carplay_switches(repo, sw);
    CHECK(n == 3);
    CHECK(!strcmp(sw[0].file, "autostart.off") && sw[0].kind == IM_SW_OFF && !strcmp(sw[0].label, "Auto-open"));
    CHECK(sw[0].nalso == 1 && !strcmp(sw[0].also[0], "autostart.run"));
    CHECK(sw[0].nclears == 1 && !strcmp(sw[0].clears[0], "autostart.retry"));
    CHECK(!strcmp(sw[1].file, "nosvs.on") && sw[1].kind == IM_SW_ON && !sw[1].nalso && !sw[1].nclears);
    CHECK(!strcmp(sw[2].file, "drive.txt") && sw[2].kind == IM_SW_PICK && sw[2].nvals == 2);
    CHECK(!strcmp(sw[2].val[1], "1") && !strcmp(sw[2].text[1], "RHD") && !strcmp(sw[2].label, "Drive side"));
    CHECK(im_sw_parse(l1, 0, &one) < 0);
    CHECK(im_sw_parse(l2, 0, &one) < 0);
    CHECK(im_sw_parse(l3, 0, &one) < 0);
    CHECK(im_sw_parse(l4, 0, &one) < 0);
    CHECK(im_sw_parse(l5, 0, &one) < 0);
    CHECK(im_sw_parse(l6, 0, &one) < 0);
    CHECK(im_sw_parse(l7, 0, &one) == 0);
    CHECK(im_sw_parse(l8, 0, &one) == 1 && one.nclears == 2 && !strcmp(one.clears[1], "c"));
    CHECK(im_sw_parse(l9, 0, &one) < 0);
    CHECK(im_sw_parse(l10, 0, &one) < 0);
    /* more lines than room: the ones kept stay as they were */
    snprintf(path, sizeof path, "%s/many.txt", g_tmp);
    put(path, "a|on|A\nb|on|B\nc|on|C\n");
    CHECK(im_switches_read(&g_env, path, 3, sw, 2) == 2 && !strcmp(sw[1].file, "b") && sw[1].pkg == 3);
    CHECK(im_switches_read(&g_env, "", 0, sw, 2) == 0);
}

static void dirs(im_pkg *p, const char *name) {
    char cmd[512];
    memset(p, 0, sizeof *p);
    snprintf(p->hdd, sizeof p->hdd, "%s/%s/cic", g_tmp, name);
    snprintf(p->set, sizeof p->set, "%s/%s/stick/CPLSET", g_tmp, name);
    snprintf(cmd, sizeof cmd, "rm -rf '%s/%s' && mkdir -p '%s/%s/stick' '%s'", g_tmp, name, g_tmp, name, p->hdd);
    if (system(cmd) != 0) exit(2);
}

static void test_toggle(const char *repo) {
    im_switch sw[IM_MAX_SWITCHES];
    im_pkg p;
    const char *code, *why;
    char w[16], path[256];
    carplay_switches(repo, sw);

    /* not on the CIC: the stick's folder alone, made when needed */
    dirs(&p, "stick_only");
    CHECK(!strcmp(row(&sw[1], p.set, 0), "nosvs.on: OFF"));
    CHECK(im_sw_toggle(&g_env, &sw[1], &p, 0, &code, &why) == 0 && there(p.set, "nosvs.on") && !there(p.hdd, "nosvs.on"));
    CHECK(!strcmp(row(&sw[1], p.set, 0), "nosvs.on: ON"));
    CHECK(!strcmp(row(&sw[0], p.set, 0), "Auto-open: ON"));
    CHECK(im_sw_toggle(&g_env, &sw[0], &p, 0, &code, &why) == 0 && there(p.set, "autostart.off"));
    CHECK(!strcmp(row(&sw[0], p.set, 0), "Auto-open: OFF"));
    CHECK(im_sw_toggle(&g_env, &sw[2], &p, 0, &code, &why) == 0);
    word(p.set, "drive.txt", w);
    CHECK(!strcmp(w, "1") && !strcmp(row(&sw[2], p.set, 0), "Drive side: RHD"));

    /* on the CIC: both, the CIC's folder read */
    dirs(&p, "cic");
    CHECK(im_sw_toggle(&g_env, &sw[1], &p, 1, &code, &why) == 0 && there(p.hdd, "nosvs.on") && there(p.set, "nosvs.on"));
    CHECK(im_sw_toggle(&g_env, &sw[1], &p, 1, &code, &why) == 0 && !there(p.hdd, "nosvs.on") && !there(p.set, "nosvs.on"));
    /* drive.txt: none is LHD, then RHD, then LHD; anything else in it is LHD */
    CHECK(!strcmp(row(&sw[2], p.hdd, 1), "Drive side: LHD"));
    CHECK(im_sw_toggle(&g_env, &sw[2], &p, 1, &code, &why) == 0);
    word(p.hdd, "drive.txt", w);
    CHECK(!strcmp(w, "1"));
    word(p.set, "drive.txt", w);
    CHECK(!strcmp(w, "1"));
    CHECK(im_sw_toggle(&g_env, &sw[2], &p, 1, &code, &why) == 0);
    word(p.hdd, "drive.txt", w);
    CHECK(!strcmp(w, "0"));
    snprintf(path, sizeof path, "%s/drive.txt", p.hdd);
    put(path, "7\r\n");
    CHECK(!strcmp(row(&sw[2], p.hdd, 1), "Drive side: LHD"));
    /* Auto-open: autostart.run on the CIC reads as off (its also); turning it on takes it, autostart.off and
       autostart.retry (its clears) */
    snprintf(path, sizeof path, "%s/autostart.run", p.hdd);
    put(path, "");
    snprintf(path, sizeof path, "%s/autostart.retry", p.hdd);
    put(path, "");
    CHECK(!strcmp(row(&sw[0], p.hdd, 1), "Auto-open: OFF"));
    CHECK(!strcmp(row(&sw[0], p.set, 0), "Auto-open: ON")); /* the stick has no autostart.run of its own */
    CHECK(im_sw_toggle(&g_env, &sw[0], &p, 1, &code, &why) == 0);
    CHECK(!there(p.hdd, "autostart.run") && !there(p.hdd, "autostart.retry") && !there(p.hdd, "autostart.off"));
    CHECK(!strcmp(row(&sw[0], p.hdd, 1), "Auto-open: ON"));
    CHECK(im_sw_toggle(&g_env, &sw[0], &p, 1, &code, &why) == 0);
    CHECK(there(p.hdd, "autostart.off") && there(p.set, "autostart.off"));
    /* autostart.retry alone is no off */
    snprintf(path, sizeof path, "%s/autostart.off", p.hdd);
    unlink(path);
    snprintf(path, sizeof path, "%s/autostart.retry", p.hdd);
    put(path, "");
    CHECK(!strcmp(row(&sw[0], p.hdd, 1), "Auto-open: ON"));

    /* the stick's folder cannot be written (a file in its place): the CIC is put back */
    dirs(&p, "broken");
    put(p.set, "not a folder");
    CHECK(im_sw_toggle(&g_env, &sw[1], &p, 1, &code, &why) != 0 && !there(p.hdd, "nosvs.on"));
    CHECK(!strcmp(code, "instmenu.switch.write_failed") && strstr(why, "on stick"));
    snprintf(path, sizeof path, "%s/drive.txt", p.hdd);
    put(path, "1\n");
    CHECK(im_sw_toggle(&g_env, &sw[2], &p, 1, &code, &why) != 0);
    word(p.hdd, "drive.txt", w);
    CHECK(!strcmp(w, "1"));
    snprintf(path, sizeof path, "%s/drive.txt", p.hdd);
    unlink(path);
    CHECK(im_sw_toggle(&g_env, &sw[2], &p, 1, &code, &why) != 0 && !there(p.hdd, "drive.txt"));
    /* nowhere to write */
    p.set[0] = 0;
    CHECK(im_sw_toggle(&g_env, &sw[1], &p, 0, &code, &why) != 0);
}

int main(int argc, char **argv) {
    if (argc != 3) { fprintf(stderr, "usage: pkg_test REPO TMPDIR\n"); return 2; }
    snprintf(g_tmp, sizeof g_tmp, "%s", argv[2]);
    test_list();
    test_builds();
    test_parse(argv[1]);
    test_toggle(argv[1]);
    printf("pkg_test: %d checks, %d failed\n", g_n, g_fail);
    return g_fail != 0;
}
