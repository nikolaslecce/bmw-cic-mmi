# The package contract's reader (docs/PACKAGES.md), on the stick as INSTMENU/pkg.sh. Sourced by the launcher
# (copie_scr.sh) and the default uninstaller (INSTMENU/uninstall.sh), so it shares their shell.
#
# pkg_read FILE: the P_* variables from a package.txt. 0, or 1 when it is not a package to use (the reason is echoed).
# Every value is checked here: the uninstaller removes P_HDD and the plugin's folder on the flash.
#   P_ID P_NAME P_VERSION P_PLUGIN P_HDD P_SET P_BUILDS P_REQUIRES P_REBOOT P_PROGRESS
#   P_LOGS, and its words P_LOGDIR (on the CIC), P_LOGSTICK (the stick's folder), P_LOGSYS ("sys" or empty)
# PKG_LOUD=1: a key this launcher does not know (a newer stick's) is echoed too. It is not an error.

pkg_bad() { # pkg_bad FILE WHAT
    echo "PKG_REFUSED $1: $2"
    return 1
}

# 0 when every word of $2 (split at spaces, no file names made of them: set -f) is made of letters, digits and
# "._/-" ($3 "ids": lower case letters and digits). $1 the file and $4 the key, for the message.
pkg_words() { # pkg_words FILE "WORDS" CLASS KEY
    set -f
    for PKG_W in $2; do
        case "$3:$PKG_W" in
        ids:*[!a-z0-9]* | any:*[!A-Za-z0-9._/-]*)
            set +f
            pkg_bad "$1" "$4 '$2'"
            return 1
            ;;
        esac
    done
    set +f
    return 0
}

pkg_read() { # pkg_read FILE
    P_ID= P_NAME= P_VERSION= P_PLUGIN= P_HDD= P_LOGS= P_SET= P_BUILDS=known P_REQUIRES= P_REBOOT=defer P_PROGRESS=
    P_LOGDIR= P_LOGSTICK= P_LOGSYS=
    [ -f "$1" ] || { pkg_bad "$1" "no such file"; return 1; }
    while IFS= read -r PKG_L || [ -n "$PKG_L" ]; do
        case "$PKG_L" in '' | '#'*) continue ;; esac
        PKG_K=${PKG_L%%=*}
        PKG_V=${PKG_L#*=}
        [ "$PKG_K" != "$PKG_L" ] || { pkg_bad "$1" "line '$PKG_L'"; return 1; }
        case "$PKG_K" in
        id) P_ID=$PKG_V ;;
        name) P_NAME=$PKG_V ;;
        version) P_VERSION=$PKG_V ;;
        plugin) P_PLUGIN=$PKG_V ;;
        hdd) P_HDD=$PKG_V ;;
        logs) P_LOGS=$PKG_V ;;
        set) P_SET=$PKG_V ;;
        builds) P_BUILDS=$PKG_V ;;
        requires) P_REQUIRES=$PKG_V ;;
        reboot) P_REBOOT=$PKG_V ;;
        progress) P_PROGRESS=$PKG_V ;;
        *) [ "$PKG_LOUD" = 1 ] && echo "PKG_KEY_UNKNOWN $1: $PKG_K (not used)" ;;
        esac
    done <"$1"
    pkg_check "$1"
}

pkg_check() { # pkg_check FILE
    case "$P_ID" in '' | *[!a-z0-9]*) pkg_bad "$1" "id '$P_ID'"; return 1 ;; esac
    case "$P_NAME" in '' | *'|'*) pkg_bad "$1" "name '$P_NAME'"; return 1 ;; esac
    case "$P_VERSION" in *[!A-Za-z0-9._-]*) pkg_bad "$1" "version '$P_VERSION'"; return 1 ;; esac
    # plugin: FOLDER/FILE under the flash's Plugins/, nothing else
    case "$P_PLUGIN" in ?*/?*) ;; *) pkg_bad "$1" "plugin '$P_PLUGIN'"; return 1 ;; esac
    case "$P_PLUGIN" in */*/* | .* | */.* | *[!A-Za-z0-9_./-]*) pkg_bad "$1" "plugin '$P_PLUGIN'"; return 1 ;; esac
    # hdd: one folder of /mnt/hbdebug, never BMW's crash dumps (core) or the launcher's (mmi)
    PKG_N=${P_HDD#/mnt/hbdebug/}
    case "$PKG_N" in "$P_HDD" | '' | *[!a-z0-9_]* | core | mmi) pkg_bad "$1" "hdd '$P_HDD'"; return 1 ;; esac
    if [ -n "$P_LOGS" ]; then
        pkg_words "$1" "$P_LOGS" any logs || return 1
        PKG_W=0
        for PKG_X in $P_LOGS; do
            PKG_W=$((PKG_W + 1))
            case "$PKG_W" in 1) P_LOGDIR=$PKG_X ;; 2) P_LOGSTICK=$PKG_X ;; 3) P_LOGSYS=$PKG_X ;; *) P_LOGSYS=bad ;; esac
        done
        case "$P_LOGDIR" in "$P_HDD"/*) ;; *) pkg_bad "$1" "logs: '$P_LOGDIR' is not in $P_HDD"; return 1 ;; esac
        case "$P_LOGDIR" in *..* | */.*) pkg_bad "$1" "logs '$P_LOGDIR'"; return 1 ;; esac
        case "$P_LOGSTICK" in '' | *[!A-Za-z0-9_]*) pkg_bad "$1" "logs: stick folder '$P_LOGSTICK'"; return 1 ;; esac
        case "$P_LOGSYS" in '' | sys) ;; *) pkg_bad "$1" "logs '$P_LOGS'"; return 1 ;; esac
    fi
    case "$P_SET" in *[!A-Za-z0-9_]*) pkg_bad "$1" "set '$P_SET'"; return 1 ;; esac
    pkg_words "$1" "$P_BUILDS" any builds || return 1
    case "$P_BUILDS" in '' | *[./]*) pkg_bad "$1" "builds '$P_BUILDS'"; return 1 ;; esac
    pkg_words "$1" "$P_REQUIRES" ids requires || return 1
    case "$P_REBOOT" in defer | self) ;; *) pkg_bad "$1" "reboot '$P_REBOOT'"; return 1 ;; esac
    case "$P_PROGRESS" in '') ;; /tmp/*) ;; *) pkg_bad "$1" "progress '$P_PROGRESS'"; return 1 ;; esac
    case "$P_PROGRESS" in */*/*/* | *..* | *[!A-Za-z0-9_./]*) pkg_bad "$1" "progress '$P_PROGRESS'"; return 1 ;; esac
    return 0
}
