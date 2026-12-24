#!/bin/ksh
# Uninstalls one package from the CIC: the default uninstall.sh of a package that has none of its own
# (docs/PACKAGES.md), run by the install stick's launcher as INSTMENU/uninstall.sh PACKAGE.TXT.
#
#   flash /mnt/EFS_RO/Hmi/data/ro/Plugins/<the plugin's folder>   (package.txt: plugin)
#   alt   /mnt/hbuser/*/ro/Plugins/<the plugin's folder> (if present)
#   HDD   the package's folder (package.txt: hdd): programs, settings, keys, pairing state
# The other packages' files are never touched. The flash goes first: if the plugin cannot be removed there, the HDD
# files it needs stay. Logs the launcher has not moved yet are copied to UNINSTALL/<id>/ on the stick.
#
# PKG_PROGRESS  a file: each step writes "<pct> <text>" (or "ERR <text>") to it for the menu's progress bar.
# PKG_REBOOT    a file: created as soon as something was removed; the launcher then restarts the CIC.
# Exit 0: removed, or nothing there. 2: no package.txt it can use. 85: the flash could not be made writable.
# 86: files left. Output: the launcher's INSTALL.TXT. The CIC has no rmdir: directories go with rm -R.
USB=${USB:-/fs/usb0}
FLASH=/mnt/EFS_RO
flush() {
    /bin/sync 2>/dev/null
    sync 2>/dev/null
}
prog() {
    [ -n "$PKG_PROGRESS" ] && echo "$*" >"$PKG_PROGRESS"
    return 0
}
changed() { [ -n "$PKG_REBOOT" ] && : >"$PKG_REBOOT"; }
fail() { # fail CODE TEXT
    echo "UNINSTALL_FAILED $2"
    flush
    prog "ERR $2 - SEE INSTALL.TXT"
    exit "$1"
}
[ -f "${0%/*}/pkg.sh" ] || {
    echo "UNINSTALL_NO_PKG_SH ${0%/*}/pkg.sh"
    exit 2
}
. "${0%/*}/pkg.sh"
pkg_read "$1" || {
    echo "UNINSTALL_USAGE PACKAGE.TXT"
    exit 2
}
typeset -u NAME="$P_NAME"
SUB=${P_PLUGIN%/*}
HDD=$P_HDD
LOGDIR=${P_LOGDIR:-$HDD/logs}

# Removes a plugin folder: its files one by one, then the folder. 1 when a file is left; an empty folder left is none.
remove_dir() {
    LEFT=0
    for F in "$1"/* "$1"/.[!.]*; do
        [ -f "$F" ] || continue
        if rm -f "$F" && [ ! -f "$F" ]; then
            echo "REMOVED $F"
            changed
        else
            echo "REMOVE_FAILED $F"
            LEFT=1
        fi
    done
    [ "$LEFT" = 0 ] || return 1
    rm -Rf "$1"
    [ -d "$1" ] && echo "DIR_LEFT_EMPTY $1" || echo "DIR_REMOVED $1"
    return 0
}

echo "UNINSTALL $P_ID"
prog "5 SAVING LOGS"
for F in "$LOGDIR"/*; do
    [ -f "$F" ] || continue
    for D in "$USB/UNINSTALL" "$USB/UNINSTALL/$P_ID"; do [ -d "$D" ] || mkdir "$D"; done
    cp "$F" "$USB/UNINSTALL/$P_ID/${F##*/}" && echo "LOG_SAVED ${F##*/}" || echo "LOG_SAVE_FAILED ${F##*/}"
done

prog "20 REMOVING PLUGIN"
T="$FLASH/Hmi/data/ro/Plugins/$SUB"
if [ -d "$T" ]; then
    flush
    mount -uw "$FLASH" || mount -u -w /dev/fs0p3 "$FLASH" || fail 85 "FLASH NOT WRITABLE"
    remove_dir "$T"
    RC=$?
    flush
    mount -ur "$FLASH" || mount -u -r /dev/fs0p3 "$FLASH" || echo "REMOUNT_RO_FAIL (until the restart)"
    flush
    [ "$RC" = 0 ] || fail 86 "PLUGIN NOT REMOVED"
else
    echo "PLUGIN_NONE $T"
fi
for ALT in /mnt/hbuser/*/ro/Plugins/$SUB; do
    [ -d "$ALT" ] || continue
    remove_dir "$ALT" || fail 86 "PLUGIN COPY NOT REMOVED"
done

prog "60 REMOVING FILES"
if [ -d "$HDD" ]; then
    changed
    # A running plugin may still write a log in between: a second try.
    rm -Rf "$HDD"
    [ -d "$HDD" ] && sleep 1 && rm -Rf "$HDD"
    if [ -d "$HDD" ]; then
        ls -lR "$HDD"
        fail 86 "FILES LEFT ON THE HARD DISK"
    fi
    echo "DIR_REMOVED $HDD"
else
    echo "HDD_NONE $HDD"
fi
flush
echo "UNINSTALLED $P_ID"
prog "100 $NAME UNINSTALLED"
exit 0
