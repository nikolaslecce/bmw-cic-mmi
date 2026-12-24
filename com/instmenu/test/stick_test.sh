#!/bin/bash
# Host test of the install stick (docs/PACKAGES.md): tools/build_stick.py's stage() puts a stick together from stand-in
# package builds, and its launcher (decoded from copie_scr.sh), CarPlay's and Android Auto's installers and the default
# uninstaller run on it with a pdksh (KSH: the CIC's ksh is one), in a mount and PID namespace (unshare) whose
# /fs/usb0, /mnt/EFS_RO, /mnt/hbdebug, /mnt/hbuser and /tmp are folders of the test. Stand-ins: the menu (writes
# TEST_CHOICE as its choice), dspload (cmp for verify; sysreboot kills every process but the namespace's first, as a
# restart would end the scripts), mount, sloginfo.
#
#   KSH=/path/to/ksh com/instmenu/test/stick_test.sh        (test/run.sh builds one into build/tools/ksh)
set -u
REPO=$(cd "$(dirname "$0")/../../.." && pwd)
KSH=${KSH:-$REPO/build/tools/ksh}
[ -x "$KSH" ] || { echo "no ksh at $KSH (set KSH)"; exit 2; }
T=$(mktemp -d)
trap 'rm -rf "$T"' EXIT
FAILS=0
CHECKS=0
ok() { # ok "what" COMMAND...
    local what=$1
    shift
    CHECKS=$((CHECKS + 1))
    if "$@"; then :; else
        FAILS=$((FAILS + 1))
        echo "FAIL [$SCEN] $what"
    fi
}
has() { grep -q -- "$2" "$1" 2>/dev/null; }
hasnt() { ! grep -q -- "$2" "$1" 2>/dev/null; }

USB=$T/usb EFS=$T/efs HB=$T/hb HU=$T/hu TMPD=$T/tmp
PLUG=$EFS/Hmi/data/ro/Plugins
mkdir -p "$EFS/bin" "$PLUG" "$HB/core" "$HU" "$TMPD" "$T/parts" "$T/root"
cp "$KSH" "$EFS/bin/ksh"
printf '#!/bin/sh\necho "fake slog"\n' >"$EFS/bin/sloginfo"
printf '#!/bin/sh\necho "mount $*"\n' >"$T/mount"
chmod 755 "$EFS/bin/sloginfo" "$T/mount"
echo "crash" >"$HB/core/HmiMain.core"

# ---- stand-in package builds ----
cat >"$T/dspload" <<'EOF'
#!/bin/sh
case "$1" in
verify) cmp -s "$2" "$3" ;;
image) [ "$2" = 2356132 ] ;;
blob) exit 0 ;;
patch) echo "patched DSP image" >"$2" ;;
sysreboot) echo "sysreboot $0" >>/tmp/REBOOTED; kill -9 -1; exit 0 ;;
*) exit 9 ;;
esac
EOF
cat >"$T/instmenu" <<'EOF'
#!/bin/sh
[ "$1" = restore ] && { echo restore >>/tmp/MENU_RESTORE; exit 0; }
cp /tmp/inst_pkgs /tmp/SEEN_PKGS
echo ran >>/tmp/MENU_RAN
[ -n "${TEST_CONFIG_REBOOT:-}" ] && echo config >/tmp/inst_reboot
echo "${TEST_CHOICE:-cancel}" >/tmp/inst_choice
exit 0
EOF
chmod 755 "$T/dspload" "$T/instmenu"
C=$T/parts/cpl/usb/CPL
mkdir -p "$C/fw" "$T/parts/cpl/usb/ICONS" "$T/parts/cpl/usb/MFI"
for f in libcicplay.so CPPlugin.so auxsrc cicaalive h264blob.bin h264blob_2363004.bin fw/rtl8821c_fw.bin; do echo "$f v1" >"$C/$f"; done
cp "$T/dspload" "$C/dspload"
cp "$REPO/cpl/src/plugin/CPPlugin.xml" "$REPO/cpl/src/plugin/CPPlugin.manifest" "$C/"
cp -r "$REPO/cpl/stick/CPLSET" "$T/parts/cpl/usb/CPLSET"
echo png >"$T/parts/cpl/usb/ICONS/exit.png"
echo cert >"$T/parts/cpl/usb/MFI/certificate.p7b"
echo key >"$T/parts/cpl/usb/MFI/identity.pk8"
A=$T/parts/aa/usb/AAP
mkdir -p "$A"
for f in libcicaa.so cicaalive aapsplash AAPlugin.so AAPlugin.xml AAPlugin.manifest; do echo "$f v1" >"$A/$f"; done
cp "$T/dspload" "$A/dspload"
echo crt >"$T/parts/aa/usb/AAHU.CRT"
echo key >"$T/parts/aa/usb/AAHU.KEY"

stage() {
    python3 - "$REPO" "$T" <<'EOF' || exit 2
import importlib.util, sys
from pathlib import Path
repo, t = Path(sys.argv[1]), Path(sys.argv[2])
spec = importlib.util.spec_from_file_location('cpl_build', repo / 'cpl/tools/build.py')
cb = importlib.util.module_from_spec(spec); spec.loader.exec_module(cb)
cb.stage_package(t / 'parts/cpl/usb/CPL', '2026.12.24')
spec = importlib.util.spec_from_file_location('build_stick', repo / 'tools/build_stick.py')
bs = importlib.util.module_from_spec(spec); spec.loader.exec_module(bs)
pkgs = bs.stage(t / 'usb', '2026.12.24', t / 'instmenu', {'cpl': t / 'parts/cpl/usb', 'aa': t / 'parts/aa/usb'})
assert sorted(pkgs) == ['aa', 'cpl'], pkgs
(t / 'usb/launcher.sh').write_bytes(bs.transform((t / 'usb/copie_scr.sh').read_bytes()))
EOF
}

# run: the launcher once, on the stick as it is; /tmp starts empty (it is RAM on the CIC).
run() {
    rm -rf "$TMPD" "$USB/INSTALL.TXT" "$USB/CPLINSTALL.TXT" "$USB/AAINSTALL.TXT" "$USB/CICINFO.TXT"
    mkdir -p "$TMPD"
    local R=$T/root
    unshare -rmpf sh -c "
set -e
mkdir -p $R/usr $R/dev $R/fs/usb0 $R/mnt/EFS_RO $R/mnt/hbdebug $R/mnt/hbuser $R/tmp
for L in bin sbin lib lib64; do [ -L $R/\$L ] || ln -s usr/\$L $R/\$L; done
mount --rbind /usr $R/usr; mount --rbind /dev $R/dev
mount --bind $USB $R/fs/usb0; mount --bind $EFS $R/mnt/EFS_RO; mount --bind $HB $R/mnt/hbdebug
mount --bind $HU $R/mnt/hbuser; mount --bind $TMPD $R/tmp; mount --bind $T/mount $R/usr/bin/mount
exec chroot $R /bin/sh -c '/mnt/EFS_RO/bin/ksh /fs/usb0/launcher.sh; echo \$? >/tmp/LAUNCHER_EXIT'
" >"$T/run.out" 2>&1
    [ -s "$T/run.out" ] && { echo "--- [$SCEN] output outside the logs:"; cat "$T/run.out"; }
    return 0
}
I=$USB/INSTALL.TXT

# ---- the stick as staged ----
SCEN=stage
stage
ok "launcher's version filled in" has "$USB/launcher.sh" 'Install menu 2026.12.24'
ok "CarPlay's package.txt" has "$USB/CPL/package.txt" '^version=2026.12.24$'
ok "Android Auto's version" has "$USB/AAP/package.txt" '^version=[0-9]'
ok "Android Auto's builds" has "$USB/AAP/package.txt" '^builds=9283417A B1107-501-1121A B1107-501-1123S B1103-500-1048A B1107-501-1123B$'
ok "Android Auto's installer as AAP/install.sh" has "$USB/AAP/install.sh" 'AAPlugin installer [0-9]'
ok "no aapsplash" test ! -e "$USB/AAP/aapsplash"
ok "INSTMENU files" test -f "$USB/INSTMENU/instmenu" -a -f "$USB/INSTMENU/pkg.sh" -a -f "$USB/INSTMENU/uninstall.sh"
ok "CarPlay's other folders" test -d "$USB/CPLSET" -a -d "$USB/ICONS" -a -d "$USB/MFI" -a -f "$USB/AAHU.CRT"

# ---- 1. a CIC without either: install both ----
SCEN=install-both
TEST_CHOICE="install cpl aa" run
ok "list: CarPlay" has "$TMPD/SEEN_PKGS" '^cpl|1|0|known|CarPlay|/mnt/hbdebug/cpl|/fs/usb0/CPLSET|/fs/usb0/CPL/settings.txt$'
ok "list: Android Auto" has "$TMPD/SEEN_PKGS" '^aa|1|0|9283417A B1107-501-1121A B1107-501-1123S B1103-500-1048A B1107-501-1123B|Android Auto|/mnt/hbdebug/aap||$'
ok "CarPlay first, Android Auto (reboot=self) last" has "$I" '^INSTALL_ORDER cpl aa$'
ok "CarPlay's plugin" test -f "$PLUG/CPL/CPPlugin.so"
ok "CarPlay's files" test -f "$HB/cpl/libcicplay.so" -a -f "$HB/cpl/mfi/identity.pk8" -a -f "$HB/cpl/dvd_dm642_cpl.bin"
ok "CarPlay asked for the restart" has "$USB/CPLINSTALL.TXT" 'INSTALLED_REBOOT_ASKED'
ok "CarPlay in the registry" test -f "$HB/mmi/pkg/cpl/package.txt" -a -f "$HB/mmi/pkg/cpl/settings.txt"
ok "Android Auto's plugin" test -f "$PLUG/AAP/AAPlugin.so" -a -f "$HB/aap/libcicaa.so"
ok "Android Auto in the registry before its restart" test -f "$HB/mmi/pkg/aa/package.txt"
ok "Android Auto restarted the CIC" has "$TMPD/REBOOTED" '/mnt/hbdebug/aap/dspload'
ok "nothing ran after that restart" hasnt "$I" 'UP_TO_DATE_NO_REBOOT'
ok "Android Auto's install logged" has "$I" '^INSTALL aa [0-9]'

# ---- 2. the same stick again: nothing changed, no restart ----
SCEN=up-to-date
TEST_CHOICE="install cpl aa" run
ok "list: both installed" has "$TMPD/SEEN_PKGS" '^cpl|1|1|'
ok "list: both installed (aa)" has "$TMPD/SEEN_PKGS" '^aa|1|1|'
ok "an earlier run's registry leftovers removed" test ! -e "$HB/mmi/pkg/aa.old"
ok "CarPlay up to date" has "$USB/CPLINSTALL.TXT" 'UP_TO_DATE_NO_REBOOT'
ok "Android Auto up to date" has "$USB/AAINSTALL.TXT" 'UP_TO_DATE_NO_REBOOT'
ok "no restart" test ! -e "$TMPD/REBOOTED"
ok "the launcher ended" has "$I" '^UP_TO_DATE_NO_REBOOT$'
ok "the knob given back" test -f "$TMPD/MENU_RESTORE"
ok "the launcher's exit" has "$TMPD/LAUNCHER_EXIT" '^0$'

# ---- 3. logs to the stick, nothing chosen ----
SCEN=logs
mkdir -p "$HB/cpl/logs" "$HB/aap/logs"
echo a >"$HB/cpl/logs/plugin.log"
echo b >"$HB/aap/logs/aa.log"
run
N=$(ls "$USB/CPLOGS" | sort -n | tail -1)
ok "CarPlay's logs in CPLOGS/<n>" test -f "$USB/CPLOGS/$N/plugin.log" -a -f "$USB/CPLOGS/$N/slog.txt" -a -f "$USB/CPLOGS/$N/core/HmiMain.core"
ok "Android Auto's logs in AALOGS/" test -f "$USB/AALOGS/aa.log"
ok "moved off the CIC" test ! -e "$HB/cpl/logs/plugin.log" -a ! -e "$HB/aap/logs/aa.log"
ok "the menu told" has "$TMPD/inst_logs" '^DONE 2$'
ok "nothing installed" has "$I" '^NOTHING_INSTALLED$'
ok "no restart" test ! -e "$TMPD/REBOOTED"

# ---- 4. Config changed a switch on the CIC and asked for the restart ----
SCEN=config-restart
TEST_CONFIG_REBOOT=1 run
ok "restart after Config" has "$I" 'CONFIG_REBOOTING'
ok "restarted with the stick's helper" has "$TMPD/REBOOTED" 'inst_dspload'

# ---- 5. a package the CIC has and the stick does not ----
SCEN=cic-only
mkdir -p "$HB/mmi/pkg/perf" "$PLUG/PERF" "$HB/perf/logs"
printf 'id=perf\nname=Performance\nversion=1\nplugin=PERF/PerfPlugin.so\nhdd=/mnt/hbdebug/perf\nlogs=/mnt/hbdebug/perf/logs PERFLOGS\n' >"$HB/mmi/pkg/perf/package.txt"
echo so >"$PLUG/PERF/PerfPlugin.so"
echo l >"$HB/perf/logs/p.log"
run
ok "listed, not on the stick" has "$TMPD/SEEN_PKGS" '^perf|0|1|known|Performance|/mnt/hbdebug/perf||$'
SCEN=cic-only-uninstall
echo l >"$HB/perf/logs/p2.log"
TEST_CHOICE="uninstall perf" run
ok "its plugin removed" test ! -e "$PLUG/PERF"
ok "its folder removed" test ! -e "$HB/perf"
ok "its registry entry removed" test ! -e "$HB/mmi/pkg/perf"
ok "the default uninstaller ran" has "$I" 'UNINSTALL perf with /fs/usb0/INSTMENU/uninstall.sh'
ok "restarted" test -f "$TMPD/REBOOTED"
ok "the others left" test -f "$PLUG/CPL/CPPlugin.so" -a -f "$PLUG/AAP/AAPlugin.so"

# ---- 6. uninstall CarPlay from the menu ----
SCEN=uninstall-cpl
echo c >"$HB/cpl/logs/last.log"
TEST_CHOICE="uninstall cpl" run
ok "its plugin removed" test ! -e "$PLUG/CPL"
ok "its folder removed" test ! -e "$HB/cpl"
ok "its registry entry removed" test ! -e "$HB/mmi/pkg/cpl"
ok "Android Auto left" test -f "$PLUG/AAP/AAPlugin.so" -a -d "$HB/aap" -a -f "$HB/mmi/pkg/aa/package.txt"
ok "restarted" test -f "$TMPD/REBOOTED"

# ---- 7. REMOVE.TXT: no menu, Android Auto removed ----
SCEN=remove-txt
printf 'AA\r\n# a comment\n\nnothere\n' >"$USB/Remove.txt"
run
ok "no menu" test ! -e "$TMPD/MENU_RAN"
ok "its plugin removed" test ! -e "$PLUG/AAP"
ok "its folder removed" test ! -e "$HB/aap"
ok "its registry entry removed" test ! -e "$HB/mmi/pkg/aa"
ok "an unknown id said" has "$I" 'REMOVE_UNKNOWN nothere'
ok "restarted" test -f "$TMPD/REBOOTED"
SCEN=remove-txt-again
run
ok "nothing left to remove: no restart" test ! -e "$TMPD/REBOOTED"
ok "ended" has "$I" 'REMOVE_DONE_NO_REBOOT'
rm -f "$USB/Remove.txt"

# ---- 8. requires, order, a refused package and one that stops ----
SCEN=contract
mkpkg() { # mkpkg FOLDER ID [LINES]
    mkdir -p "$USB/$1"
    printf 'id=%s\nname=Test %s\nversion=1\nplugin=%s/P.so\nhdd=/mnt/hbdebug/%s\n%b' "$2" "$2" "$1" "$2" "${3:-}" >"$USB/$1/package.txt"
    cat >"$USB/$1/install.sh" <<EOF
[ -f /mnt/hbdebug/$2/fail ] && { echo "ERR TEST" >"\$PKG_PROGRESS"; exit 86; }
echo "$2 \$PKG \$PKG_SKIP_LOGS" >>/fs/usb0/ORDER.TXT
mkdir -p /mnt/EFS_RO/Hmi/data/ro/Plugins/$1 /mnt/hbdebug/$2
echo so >/mnt/EFS_RO/Hmi/data/ro/Plugins/$1/P.so
# quiet: no last line of its own, and no restart asked for
[ -f /mnt/hbdebug/$2/quiet ] && exit 0
: >"\$PKG_REBOOT"
echo "100 DONE $2" >"\$PKG_PROGRESS"
exit 0
EOF
}
mkpkg XA xa 'requires=xb\n'
mkpkg XB xb
mkpkg XC xc 'requires=zz\n'
mkpkg XF xf
mkpkg BADX badx 'hdd=/mnt/hbdebug/core\n'
sed -i '/^hdd=\/mnt\/hbdebug\/badx$/d' "$USB/BADX/package.txt"
TEST_CHOICE="install xa" run
ok "refused package left out" hasnt "$TMPD/SEEN_PKGS" '^badx|'
ok "refused package said" has "$I" "PKG_REFUSED /fs/usb0/BADX/package.txt: hdd '/mnt/hbdebug/core'"
ok "the required one first" has "$USB/ORDER.TXT" '^xb /fs/usb0/XB 1$'
ok "then the one chosen" test "$(cat "$USB/ORDER.TXT" | tr '\n' ' ')" = "xb /fs/usb0/XB 1 xa /fs/usb0/XA 1 "
ok "both in the registry" test -f "$HB/mmi/pkg/xa/package.txt" -a -f "$HB/mmi/pkg/xb/package.txt"
ok "the last one's own last line kept" has "$TMPD/pkg_xa_progress" '^100 DONE xa$'
ok "then the restart's" has "$TMPD/inst_progress" '^100 DONE - RESTARTING CIC$'
ok "the restart they asked for" test -f "$TMPD/REBOOTED"
rm -f "$USB/ORDER.TXT"
SCEN=contract-quiet
mkdir -p "$HB/xf"
touch "$HB/xf/quiet"
TEST_CHOICE="install xf" run
ok "a package without a last line: the launcher's" has "$TMPD/inst_progress" '^100 DONE$'
ok "no restart" test ! -e "$TMPD/REBOOTED"
rm -f "$HB/xf/quiet" "$USB/ORDER.TXT"
SCEN=contract-missing
TEST_CHOICE="install xc" run
ok "a missing requirement stops it" has "$I" 'PKG_NEEDS xc zz'
ok "the menu told" has "$TMPD/inst_progress" '^ERR xc NEEDS zz$'
ok "nothing ran" test ! -e "$USB/ORDER.TXT"
ok "said" has "$I" 'STOPPED_ON_AN_ERROR'
SCEN=contract-fail
TEST_CHOICE="install xf" run
ok "xf installed" has "$HB/mmi/pkg/xf/package.txt" '^version=1$'
rm -f "$USB/ORDER.TXT"
sed -i 's/^version=1$/version=2/' "$USB/XF/package.txt"
touch "$HB/xf/fail"
TEST_CHOICE="install xf xa" run
ok "the failing one first (it requires nothing)" has "$I" '^INSTALL_ORDER xf xb xa$'
ok "it stopped the rest" test ! -e "$USB/ORDER.TXT"
ok "its registry entry is the old one" has "$HB/mmi/pkg/xf/package.txt" '^version=1$'
ok "no leftovers" test ! -e "$HB/mmi/pkg/xf.old" -a ! -e "$HB/mmi/pkg/xf.new"
ok "said" has "$I" 'INSTALL_EXIT xf 86'
ok "its own error left for the menu" has "$TMPD/pkg_xf_progress" '^ERR TEST$'
ok "and the menu's line points at it" has "$TMPD/inst_progress" '^SEG 0 33 /tmp/pkg_xf_progress TEST XF$'
ok "stopped" has "$I" 'STOPPED_ON_AN_ERROR'
ok "no restart: nothing asked for one" test ! -e "$TMPD/REBOOTED"

echo "stick_test: $CHECKS checks, $FAILS failed"
[ "$FAILS" = 0 ]
