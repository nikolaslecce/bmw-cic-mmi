#!/bin/ksh
# CarPlay (CPPlugin) installer for the BMW CIC HIGH: the CarPlay package's install.sh (docs/PACKAGES.md), on the stick
# as CPL/install.sh, run by the install stick's launcher (com/instmenu).
#
#  1. Copies dspload from the stick to /tmp: the helper for byte compares and the DSP image.
#  2. CPL/cpl_install.sh: logs to the stick, CarPlay's files, its settings.
#  3. Asks for the restart only if something changed (so it never loops); the launcher restarts the CIC once, at the
#     end of everything it runs.
# Its report goes to the stick only: CPLINSTALL.TXT.
#
# From the launcher:
#   USB            the stick (/fs/usb0); PKG its CPL/ folder.
#   PKG_PROGRESS   a file: each step writes "<pct> <text>" (or "ERR <text>") to it for the menu's progress bar.
#   PKG_REBOOT     a file: created when something changed (the CIC has to restart). Exit 86 when the install stopped
#                  on an error.
#   PKG_SKIP_LOGS  set: the logs are not collected (the launcher has done it).
PATH=/bin:/usr/bin:/sbin:/usr/sbin:/opt/bin:/mnt/EFS_RO/opt/bin:/mnt/EFS_RO/bin:/proc/boot
export PATH
umask 022
USB=${USB:-/fs/usb0}
PAY=${PKG:-$USB/CPL}
LOG="$USB/CPLINSTALL.TXT"
PLUG=/mnt/EFS_RO/Hmi/data/ro/Plugins
V=/tmp/cpl_dspload
[ -d "$PAY" ] || exit 0
VER=
if [ -f "$PAY/package.txt" ]; then
    while IFS= read -r L; do
        case "$L" in version=*) VER=${L#version=} ;; esac
    done <"$PAY/package.txt"
fi
echo "CarPlay installer ${VER:-(no version in package.txt)}" >"$LOG" || exit 80
exec >>"$LOG" 2>&1
flush() {
    /bin/sync 2>/dev/null
    sync 2>/dev/null
}
prog() {
    [ -n "$PKG_PROGRESS" ] && echo "$*" >"$PKG_PROGRESS"
    return 0
}
prog "2 STARTING"

cp "$PAY/dspload" "$V" && chmod 755 "$V" || {
    echo NO_HELPER
    prog "ERR CARPLAY: NO HELPER - SEE CPLINSTALL.TXT"
    flush
    exit 81
}
"$V" verify "$V" "$PAY/dspload" || {
    echo HELPER_BAD
    prog "ERR CARPLAY: HELPER BAD - SEE CPLINSTALL.TXT"
    flush
    exit 81
}
CHANGED=0
CPL_FAILED=0
# inst SRC DST MODE: copy only if different, verify, atomic rename
inst() {
    if "$V" verify "$2" "$1"; then
        echo "SAME $2"
        return 0
    fi
    cp "$1" "$2.new" || {
        echo "CP_FAIL $2"
        return 1
    }
    "$V" verify "$2.new" "$1" || {
        echo "VERIFY_FAIL $2"
        rm -f "$2.new"
        return 1
    }
    chmod "$3" "$2.new"
    mv -f "$2.new" "$2" || {
        echo "MV_FAIL $2"
        return 1
    }
    "$V" verify "$2" "$1" || {
        echo "FINAL_FAIL $2"
        return 1
    }
    echo "INSTALLED $2"
    CHANGED=1
}

. "$PAY/cpl_install.sh"

flush
if [ "$CPL_FAILED" = 1 ]; then
    prog "ERR CARPLAY INSTALL STOPPED - SEE CPLINSTALL.TXT"
elif [ "$CHANGED" = 1 ]; then
    prog "100 CARPLAY INSTALLED"
else
    prog "100 CARPLAY UP TO DATE"
fi
if [ "$CHANGED" = 1 ] && [ -n "$PKG_REBOOT" ]; then
    echo "INSTALLED_REBOOT_ASKED (the launcher restarts the CIC)"
    : >"$PKG_REBOOT"
elif [ "$CHANGED" = 1 ]; then
    echo "INSTALLED_RESTART_NEEDED (run without PKG_REBOOT: restart the CIC)"
else
    echo "UP_TO_DATE_NO_REBOOT"
fi
flush
[ "$CPL_FAILED" = 1 ] && exit 86
exit 0
