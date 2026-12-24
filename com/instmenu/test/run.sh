#!/bin/bash
# The install stick's host tests (Linux; no QNX toolchain, no CIC):
#   1. the stick's scripts parse with a pdksh-family ksh (the CIC's ksh is pdksh);
#   2. instmenu_pkg.h: the launcher's list, settings.txt, turning switches over (pkg_test.c);
#   3. instmenu.c compiles, against stand-in QNX headers (devctl.h, sys/procfs.h);
#   4. the stick end to end: tools/build_stick.py's stage(), the launcher, CarPlay's and Android Auto's installers and
#      the default uninstaller (stick_test.sh, in a mount and PID namespace: needs unshare -r).
# KSH: that ksh. Default build/tools/ksh, which OpenBSD's ksh (portable: github.com/ibara/oksh) makes:
#   curl -LO https://github.com/ibara/oksh/releases/download/oksh-7.6/oksh-7.6.tar.gz && tar xzf oksh-7.6.tar.gz
#   cd oksh-7.6 && ./configure && make && mkdir -p ../build/tools && cp oksh ../build/tools/ksh
set -eu
REPO=$(cd "$(dirname "$0")/../../.." && pwd)
export KSH=${KSH:-$REPO/build/tools/ksh}
[ -x "$KSH" ] || { sed -n '8,10p' "$0"; echo "no ksh at $KSH: set KSH, or build one as above"; exit 2; }
T=$(mktemp -d)
trap 'rm -rf "$T"' EXIT
IM=$REPO/com/instmenu

echo "== 1. ksh -n"
for f in "$IM"/installer/*.sh "$REPO"/cpl/installer/install.sh "$REPO"/cpl/installer/cpl_install.sh \
    "$REPO"/aa/installer/copie_scr.plain.sh; do
    "$KSH" -n "$f" || { echo "FAIL $f"; exit 1; }
done
echo ok

echo "== 2. pkg_test"
gcc -std=gnu99 -Wall -Wextra -Wno-unused-function -Wno-format-truncation -I"$IM/src" "$IM/test/pkg_test.c" -o "$T/pkg_test"
"$T/pkg_test" "$REPO" "$T"

echo "== 3. instmenu.c against stand-in QNX headers"
mkdir -p "$T/inc/sys"
cat >"$T/inc/devctl.h" <<'EOF'
#include <stddef.h>
#define EOK 0
int devctl(int fd, int dcmd, void *data, size_t n, int *info);
EOF
cat >"$T/inc/sys/procfs.h" <<'EOF'
typedef struct { unsigned long long vaddr; char path[1]; } procfs_debuginfo;
typedef struct { unsigned long long vaddr, size; unsigned flags; } procfs_mapinfo;
#define DCMD_PROC_MAPDEBUG_BASE 1
#define DCMD_PROC_MAPINFO 2
#define PROT_NOCACHE 0x800
#define MAP_PHYS 0x10000
EOF
gcc -std=gnu99 -fsyntax-only -Wall -Wextra -Werror -Wdeclaration-after-statement -Wno-unused-parameter -Wno-sign-compare \
    -Wno-missing-field-initializers -Wno-format-truncation -DIM_VERSION='"test"' -I"$T/inc" -I"$IM/src" \
    -I"$REPO/cpl/src/plugin" "$IM/src/instmenu.c"
echo ok

echo "== 4. stick_test"
"$IM/test/stick_test.sh"
