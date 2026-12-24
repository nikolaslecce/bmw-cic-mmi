#!/bin/ksh
# The install stick's launcher for the BMW CIC HIGH (encoded as /fs/usb0/copie_scr.sh). It installs, updates and
# removes the packages the stick carries (docs/PACKAGES.md), chosen on the CIC's screen with the iDrive knob
# (INSTMENU/instmenu).
#
#  1. REMOVE.TXT at the stick's root: uninstalls the packages it names (one id a line), with no menu and nothing else,
#     restarts the CIC if anything was removed, and ends. For a CIC whose HmiMain does not start, where the menu
#     cannot run (it reads the iDrive controller from HmiMain).
#  2. Finds the packages: each */package.txt on the stick, then each package the CIC has from an earlier install
#     (/mnt/hbdebug/mmi/pkg/<id>/package.txt) that the stick does not carry. A package is installed when its plugin
#     file is on the flash.
#  3. Gives the menu the list (/tmp/inst_pkgs), starts it and waits for the choice (/tmp/inst_choice): "install <id>
#     ...", "uninstall <id>", "cancel", or "none <code>" (no menu). Meanwhile the packages' logs go from the CIC to the
#     stick (the menu shows it bottom right).
#  4. Runs what was chosen: each package's install.sh (the packages it requires first, one that restarts the CIC
#     itself last), or its uninstall (its own uninstall.sh, else INSTMENU/uninstall.sh). One that stops stops the rest.
#     After an install, its package.txt (and settings.txt) go to /mnt/hbdebug/mmi/pkg/<id>/; an uninstall removes them.
#  5. Restarts the CIC once, if a package or the menu's Config asked for it (/tmp/inst_reboot).
# Its report: INSTALL.TXT. The menu's: INSTMENU.TXT. Each package's own: CPLINSTALL.TXT, AAINSTALL.TXT, ...
PATH=/bin:/usr/bin:/sbin:/usr/sbin:/opt/bin:/mnt/EFS_RO/opt/bin:/mnt/EFS_RO/bin:/proc/boot
export PATH
umask 022
USB=/fs/usb0
DIR="$USB/INSTMENU"
PLUG=/mnt/EFS_RO/Hmi/data/ro/Plugins
MMI=/mnt/hbdebug/mmi
REG="$MMI/pkg"
M=/tmp/instmenu
LIST=/tmp/inst_pkgs
CHOICE=/tmp/inst_choice
PR=/tmp/inst_progress
RB=/tmp/inst_reboot
LS=/tmp/inst_logs
UP=/tmp/uninst_progress
LOG="$USB/INSTALL.TXT"
[ -d "$DIR" ] || exit 0
echo "Install menu @VERSION@" >"$LOG" || exit 80
exec >>"$LOG" 2>&1
date
flush() {
    /bin/sync 2>/dev/null
    sync 2>/dev/null
}
[ -f "$DIR/pkg.sh" ] || {
    echo "NO_PKG_SH $DIR/pkg.sh"
    flush
    exit 82
}
. "$DIR/pkg.sh"

# Files of an earlier run (a stale "100" would end the progress screen early).
rm -f "$CHOICE" "$PR" "$RB" "$LS" "$LIST" "$UP" /tmp/pkg_*_progress /tmp/aap_progress
# What an install that restarted the CIC itself left of the registry's change (reg_save).
rm -Rf "$REG"/*.new "$REG"/*.old

# ---- the packages ----
# PKGS: their package.txt files, the stick's first (one id once). STICK_IDS: the ids on the stick.
PKGS=
IDS=
PKG_LOUD=1
for PF in "$USB"/*/package.txt; do
    [ -f "$PF" ] || continue
    F=${PF%/package.txt}
    F=${F##*/}
    case "$F" in *[!A-Za-z0-9_]*)
        echo "PKG_FOLDER_REFUSED $F"
        continue
        ;;
    esac
    pkg_read "$PF" || continue
    case " $IDS " in *" $P_ID "*)
        echo "PKG_TWICE $P_ID: $PF not used"
        continue
        ;;
    esac
    IDS="$IDS $P_ID"
    PKGS="$PKGS $PF"
    echo "ON_STICK $P_ID ${P_VERSION:-(no version)} in $F/"
done
STICK_IDS=$IDS
for PF in "$REG"/*/package.txt; do
    [ -f "$PF" ] || continue
    pkg_read "$PF" || continue
    D=${PF%/package.txt}
    [ "${D##*/}" = "$P_ID" ] || {
        echo "REG_REFUSED $PF: its id is $P_ID"
        continue
    }
    case " $IDS " in *" $P_ID "*) continue ;; esac
    [ -f "$PLUG/$P_PLUGIN" ] || {
        echo "REG_NOT_INSTALLED $P_ID: no $P_PLUGIN on the flash, entry not used"
        continue
    }
    IDS="$IDS $P_ID"
    PKGS="$PKGS $PF"
    echo "ON_CIC_ONLY $P_ID ${P_VERSION:-(no version)}"
done
PKG_LOUD=0

# pkg_find ID: its P_* and PF. 1 when there is no such package.
pkg_find() {
    for PF in $PKGS; do
        pkg_read "$PF" && [ "$P_ID" = "$1" ] && return 0
    done
    return 1
}
installed() { [ -f "$PLUG/$P_PLUGIN" ]; }
# The registry's copy of a package: kept beside the old one until its install has ended (reg_done / reg_back).
reg_save() { # reg_save: the package of P_* and PF
    RD=${PF%/package.txt}
    for X in "$MMI" "$REG"; do
        [ -d "$X" ] || mkdir "$X" || return 1
    done
    rm -Rf "$REG/$P_ID.new" "$REG/$P_ID.old"
    mkdir "$REG/$P_ID.new" || return 1
    for X in package.txt settings.txt uninstall.sh; do
        [ -f "$RD/$X" ] || continue
        cp "$RD/$X" "$REG/$P_ID.new/$X" || {
            rm -Rf "$REG/$P_ID.new"
            return 1
        }
    done
    if [ -d "$REG/$P_ID" ]; then
        mv "$REG/$P_ID" "$REG/$P_ID.old" || {
            rm -Rf "$REG/$P_ID.new"
            return 1
        }
    fi
    mv "$REG/$P_ID.new" "$REG/$P_ID" || {
        [ -d "$REG/$P_ID.old" ] && mv "$REG/$P_ID.old" "$REG/$P_ID"
        return 1
    }
    echo "REG_SAVED $P_ID ${P_VERSION:-(no version)}"
}
reg_done() { rm -Rf "$REG/$1.old"; }
reg_back() { # the install stopped: the entry it had before, or none
    rm -Rf "$REG/$1"
    if [ -d "$REG/$1.old" ]; then
        mv "$REG/$1.old" "$REG/$1" && echo "REG_KEPT_OLD $1"
    else
        echo "REG_NONE $1"
    fi
}
reg_drop() {
    rm -Rf "$REG/$1" "$REG/$1.old" "$REG/$1.new"
    echo "REG_REMOVED $1"
}

for PF in $PKGS; do
    pkg_read "$PF"
    if installed; then
        echo "ON_CIC $P_ID"
    elif [ -d "$P_HDD" ]; then
        # Files in its HDD folder without its plugin (an earlier test, a removal that stopped half way) are no package
        # the HMI loads: logged only.
        echo "LEFT_ON_CIC $P_HDD (no $P_PLUGIN on the flash)"
    fi
done

# Restart via dspload, the helper CarPlay and Android Auto carry (CarPlay's install leaves its copy in /tmp).
do_reboot() {
    RBIN=
    if [ -x /tmp/cpl_dspload ]; then
        RBIN=/tmp/cpl_dspload
    else
        for H in "$USB/CPL/dspload" "$USB/AAP/dspload" /mnt/hbdebug/cpl/dspload /mnt/hbdebug/aap/dspload; do
            [ -f "$H" ] || continue
            if cp "$H" /tmp/inst_dspload && chmod 755 /tmp/inst_dspload && /tmp/inst_dspload verify /tmp/inst_dspload "$H"; then
                RBIN=/tmp/inst_dspload
                echo "REBOOT_HELPER $H"
                break
            fi
            rm -f /tmp/inst_dspload
        done
    fi
    flush
    if [ -n "$RBIN" ]; then
        "$RBIN" sysreboot
        echo "REBOOT_FAILED rc=$?"
    else
        echo "REBOOT_NO_HELPER"
    fi
    rm -f /tmp/inst_dspload
}

# run_uninstall: the package of P_* and PF. Its own uninstall.sh, else the stick's default; then its registry entry.
run_uninstall() {
    UD=${PF%/package.txt}
    U="$DIR/uninstall.sh"
    [ -f "$UD/uninstall.sh" ] && U="$UD/uninstall.sh"
    rm -f "$UP"
    echo "UNINSTALL $P_ID with $U"
    flush
    USB=$USB PKG=$UD PKG_PROGRESS=$UP PKG_REBOOT=$RB ksh "$U" "$PF"
    RC=$?
    echo "UNINSTALL_EXIT $P_ID $RC"
    [ "$RC" = 0 ] || return 1
    reg_drop "$P_ID"
    return 0
}

# ---- 1. REMOVE.TXT: uninstall only, no menu ----
# Any letter case (made on a PC, the stick may have it as remove.txt).
RMF=
for F in "$USB"/[Rr][Ee][Mm][Oo][Vv][Ee].[Tt][Xx][Tt]; do [ -f "$F" ] && RMF=$F; done
if [ -n "$RMF" ]; then
    echo "${RMF##*/}: uninstall only, no menu"
    FAILED=0
    typeset -l RID
    while IFS= read -r RID || [ -n "$RID" ]; do
        RID=${RID%%[!a-z0-9]*} # up to a space, a comment or the CR of a line written on Windows
        [ -n "$RID" ] || continue
        if pkg_find "$RID"; then
            run_uninstall || FAILED=1
        else
            echo "REMOVE_UNKNOWN $RID (neither on the stick nor installed by this menu)"
        fi
    done <"$RMF"
    flush
    if [ -f "$RB" ]; then
        echo "REMOVED_REBOOTING"
        do_reboot
    fi
    [ "$FAILED" = 1 ] && echo "REMOVE_STOPPED_ON_AN_ERROR" || echo "REMOVE_DONE_NO_REBOOT"
    flush
    exit 0
fi

[ -n "$STICK_IDS" ] || {
    echo NOTHING_ON_STICK
    flush
    exit 81
}

# ---- 2. the menu ----
# One line a package: id|on the stick|installed|builds|name|HDD folder|settings folder on the stick|settings.txt
: >"$LIST"
for PF in $PKGS; do
    pkg_read "$PF"
    LD=${PF%/package.txt}
    OS=0
    case " $STICK_IDS " in *" $P_ID "*) OS=1 ;; esac
    OC=0
    installed && OC=1
    SD=
    [ -n "$P_SET" ] && SD="$USB/$P_SET"
    SF=
    [ -f "$LD/settings.txt" ] && SF="$LD/settings.txt"
    echo "$P_ID|$OS|$OC|$P_BUILDS|$P_NAME|$P_HDD|$SD|$SF" >>"$LIST"
done
cp "$DIR/instmenu" "$M" && chmod 755 "$M" || {
    echo NO_MENU
    flush
    exit 82
}
LD_LIBRARY_PATH=/usr/lib:/lib:/lib/dll:/proc/boot:$LD_LIBRARY_PATH "$M" </dev/null >/dev/null 2>&1 &
MP=$!
echo "MENU_STARTED pid $MP"

# The packages' logs, CIC -> stick (moved: they are deleted on the CIC once copied). The status for the menu goes to
# $LS: COPYING, then DONE <files> or ERR <files>. The installers then have none left to copy (PKG_SKIP_LOGS).
# A package's logs=DIR FOLDER sys: a folder FOLDER/<n> for each run, the first free of 1..30, with the system log and
# BMW's crash dumps, while its HDD folder is there. Without sys: the files into FOLDER/ itself. No arithmetic for <n>.
logs_numbered() {
    L=
    [ -d "$USB/$P_LOGSTICK" ] || mkdir "$USB/$P_LOGSTICK"
    for K in 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 19 20 21 22 23 24 25 26 27 28 29 30; do
        [ -d "$USB/$P_LOGSTICK/$K" ] && continue
        L="$USB/$P_LOGSTICK/$K"
        break
    done
    if [ -z "$L" ] || ! mkdir "$L"; then
        echo "LOGS_NO_DIR ($P_LOGSTICK holds 30 folders: copy it off the stick and delete it; $P_ID's logs left on the car)"
        return 1
    fi
    LBAD=0
    echo "LOGS $P_ID -> $P_LOGSTICK/${L##*/}"
    sloginfo >"$L/slog.txt" 2>&1 && echo "LOG_SLOG" || echo "LOG_SLOG_FAILED"
    if [ -d /mnt/hbdebug/core ] && mkdir "$L/core"; then
        ls -l /mnt/hbdebug/core >"$L/core/ls.txt" 2>&1
        for LF in /mnt/hbdebug/core/*; do
            [ -f "$LF" ] || continue
            cp "$LF" "$L/core/" && echo "LOG_CORE_COPIED ${LF##*/}" || {
                echo "LOG_CORE_COPY_FAILED ${LF##*/}"
                LBAD=1
            }
        done
    fi
    logs_move "$L" || LBAD=1
    return $LBAD
}
logs_move() { # logs_move TO: the files of P_LOGDIR, moved
    MBAD=0
    for LF in "$P_LOGDIR"/*; do
        [ -f "$LF" ] || continue
        if cp "$LF" "$1/${LF##*/}" && rm -f "$LF"; then
            N=$((N + 1))
            echo "LOG_COPIED $P_ID/${LF##*/}"
        else
            echo "LOG_COPY_FAILED $P_ID/${LF##*/}"
            MBAD=1
        fi
    done
    return $MBAD
}
logs_copy() {
    echo COPYING >"$LS"
    N=0
    BAD=0
    for PF in $PKGS; do
        pkg_read "$PF" && [ -n "$P_LOGDIR" ] || continue
        if [ "$P_LOGSYS" = sys ]; then
            [ -d "$P_HDD" ] || continue
            logs_numbered || BAD=1
        else
            [ -d "$P_LOGDIR" ] || continue
            [ -d "$USB/$P_LOGSTICK" ] || mkdir "$USB/$P_LOGSTICK" || {
                echo "LOGS_NO_DIR $P_LOGSTICK ($P_ID's logs left on the car)"
                BAD=1
                continue
            }
            logs_move "$USB/$P_LOGSTICK" || BAD=1
        fi
    done
    flush
    if [ "$BAD" = 0 ]; then echo "DONE $N" >"$LS"; else echo "ERR $N" >"$LS"; fi
    echo "LOGS_DONE files $N, errors $BAD"
}
logs_copy &
LP=$!
flush
while [ ! -s "$CHOICE" ] && kill -0 "$MP" 2>/dev/null; do sleep 1; done
C=
ARGS=
[ -s "$CHOICE" ] && read C ARGS <"$CHOICE"
echo "CHOICE ${C:-(the menu ended without one)} $ARGS"

# After the menu has ended: HmiMain gets the knob back if the menu could not give it back itself.
menu_end() {
    wait "$LP"
    wait "$MP"
    echo "MENU_EXIT $?"
    "$M" restore
    echo "KNOB_RESTORE $?"
    flush
}

case "$C" in
install | uninstall) ;;
*)
    echo NOTHING_INSTALLED
    menu_end
    if [ -f "$RB" ]; then
        echo "CONFIG_REBOOTING"
        do_reboot
    fi
    exit 0
    ;;
esac

# The menu's progress screen ends at a line "100 ..." or "ERR ...". prog_end FILE OK|ERR TEXT: the package's own last
# line (FILE) when it is one of those, else TEXT, so the menu does not wait for one that never comes.
prog_end() {
    PL=
    [ -s "$1" ] && read PL <"$1"
    case "$2:$PL" in OK:100* | ERR:ERR*) return 0 ;; esac
    echo "$3" >"$PR"
}

echo "0 FINISHING THE LOG COPY" >"$PR"
wait "$LP" # the (un)installers must not move the logs while they are being copied
FAILED=0
WHAT=INSTALLED

# ---- 3. uninstall ----
if [ "$C" = uninstall ]; then
    WHAT=UNINSTALLED
    set -- $ARGS
    if pkg_find "$1"; then
        typeset -u UNAME="$P_NAME"
        echo "SEG 0 100 $UP $UNAME" >"$PR"
        if run_uninstall; then prog_end "$UP" OK "100 $UNAME UNINSTALLED"; else
            FAILED=1
            prog_end "$UP" ERR "ERR $UNAME NOT UNINSTALLED - SEE INSTALL.TXT"
        fi
    else
        echo "UNINSTALL_UNKNOWN $1"
        echo "ERR NO SUCH PACKAGE: $1" >"$PR"
        FAILED=1
    fi
fi

# ---- 4. install ----
# NEED: the ids chosen that the stick carries, and the stick's packages they require (also when installed: a newer
# package may need its newer version). A required package the stick does not carry must be installed already.
NEED=
need_add() {
    case " $NEED " in *" $1 "*) return 0 ;; esac
    NEED="$NEED $1"
    MORE=1
}
if [ "$C" = install ]; then
    for I in $ARGS; do
        case " $STICK_IDS " in *" $I "*) need_add "$I" ;; *) echo "CHOICE_NOT_ON_STICK $I" ;; esac
    done
    MORE=1
    while [ "$MORE" = 1 ] && [ "$FAILED" = 0 ]; do
        MORE=0
        for I in $NEED; do
            pkg_find "$I"
            REQ=$P_REQUIRES
            for R in $REQ; do
                case " $STICK_IDS " in *" $R "*)
                    need_add "$R"
                    continue
                    ;;
                esac
                pkg_find "$R" && installed && continue
                echo "PKG_NEEDS $I $R (neither on the stick nor installed)"
                echo "ERR $I NEEDS $R" >"$PR"
                FAILED=1
            done
        done
    done
    # ORDER: a package after those it requires; one that restarts the CIC itself (reboot=self) after all the others.
    ORDER=
    LEFT=$NEED
    while [ -n "$LEFT" ] && [ "$FAILED" = 0 ]; do
        DEFER_LEFT=0
        for I in $LEFT; do
            pkg_find "$I"
            [ "$P_REBOOT" = self ] || DEFER_LEFT=1
        done
        NEXT=
        MOVED=0
        for I in $LEFT; do
            pkg_find "$I"
            READY=1
            [ "$P_REBOOT" = self ] && [ "$DEFER_LEFT" = 1 ] && READY=0
            for R in $P_REQUIRES; do
                case " $ORDER " in *" $R "*) continue ;; esac
                case " $LEFT " in *" $R "*) READY=0 ;; esac
            done
            if [ "$READY" = 1 ]; then
                ORDER="$ORDER $I"
                MOVED=1
            else
                NEXT="$NEXT $I"
            fi
        done
        [ "$MOVED" = 1 ] || {
            echo "PKG_ORDER_LOOP$LEFT"
            echo "ERR PACKAGES REQUIRE EACH OTHER" >"$PR"
            FAILED=1
        }
        LEFT=$NEXT
    done
    echo "INSTALL_ORDER$ORDER"
    K=0
    for I in $ORDER; do K=$((K + 1)); done
    J=0
    for I in $ORDER; do
        [ "$FAILED" = 0 ] || break
        pkg_find "$I"
        LO=$((100 * J / K))
        J=$((J + 1))
        HI=$((100 * J / K))
        PFILE=${P_PROGRESS:-/tmp/pkg_${P_ID}_progress}
        rm -f "$PFILE"
        typeset -u UNAME="$P_NAME"
        echo "SEG $LO $HI $PFILE $UNAME" >"$PR"
        echo "INSTALL $P_ID ${P_VERSION:-(no version)}"
        reg_save || echo "REG_SAVE_FAILED $P_ID (its install runs all the same)"
        flush
        ID=$P_ID
        USB=$USB PKG=${PF%/package.txt} PKG_PROGRESS=$PFILE PKG_REBOOT=$RB PKG_SKIP_LOGS=1 ksh "${PF%/package.txt}/install.sh"
        RC=$?
        echo "INSTALL_EXIT $ID $RC"
        if [ "$RC" = 0 ]; then
            reg_done "$ID"
            [ "$J" = "$K" ] && prog_end "$PFILE" OK "100 DONE"
        else
            reg_back "$ID"
            FAILED=1
            prog_end "$PFILE" ERR "ERR $UNAME STOPPED - SEE INSTALL.TXT"
        fi
    done
    [ -n "$ORDER" ] || [ "$FAILED" = 1 ] || {
        echo "NOTHING_TO_INSTALL"
        echo "ERR NOTHING TO INSTALL" >"$PR"
        FAILED=1
    }
fi

# ---- 5. the restart ----
flush
if [ -f "$RB" ]; then
    if [ "$FAILED" = 1 ]; then
        echo "FAILED_REBOOTING (changes need the restart)"
        sleep 8 # the error stays on the screen
    else
        echo "${WHAT}_REBOOTING"
        echo "100 DONE - RESTARTING CIC" >"$PR"
        sleep 4
    fi
    do_reboot
fi
[ "$FAILED" = 1 ] && echo "STOPPED_ON_AN_ERROR" || echo "UP_TO_DATE_NO_REBOOT"
menu_end
exit 0
