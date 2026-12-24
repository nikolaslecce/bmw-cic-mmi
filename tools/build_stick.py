#!/usr/bin/env python3
"""Build the install stick: the menu (com/instmenu) and the packages it installs, updates and removes
(docs/PACKAGES.md).

Each package is built by its own build into OUT/<id>/ (CarPlay: cpl/tools/build.py; Android Auto: aa/tools/build.py,
upstream's, as it is). This script builds the menu, puts the stick together in OUT/usb/ and makes the release zip.

Requirements: those of each package's build (QNX_HOST and QNX_TARGET for all; CarPlay's TI_CGT, ICONS_DIR, MFI_DIR ...:
cpl/README.md; Android Auto's: aa/README.md).

Usage:  python3 tools/build_stick.py [--out DIR] [--packages cpl,aa] [--no-blob]     (DIR defaults to out/)
Result: DIR/usb/                    copy its contents to the root of a FAT32 stick:
          copie_scr.sh              the launcher (encoded; com/instmenu/installer/copie_scr.plain.sh)
          VERSION                   the stick's version: CPL_VERSION (cpl/src/cic/cpl_paths.h)
          INSTMENU/                 instmenu, pkg.sh, uninstall.sh
          CPL/ CPLSET/ ICONS/ MFI/  CarPlay (MFI/ only with MFI_DIR)
          AAP/ AAHU.CRT AAHU.KEY    Android Auto (the certificate only when aa/certs/ has one); AAP/install.sh is its
                                    own installer, AAP/package.txt com/instmenu/wrap/aa/package.txt filled in
        DIR/cic_mmi-<version>.zip   the stick without MFI/ and the Android Auto certificate, with the licences
"""
import argparse
import importlib.util
import re
import shutil
import subprocess
import sys
import zipfile
from pathlib import Path

sys.dont_write_bytecode = True
REPO = Path(__file__).resolve().parents[1]
CPL = REPO / 'cpl'
AA = REPO / 'aa'
IM = REPO / 'com/instmenu'
PACKAGES = ('cpl', 'aa')

GF_SYMS = {'gf_dev_attach', 'gf_display_attach', 'gf_surface_attach_by_sid', 'gf_surface_get_info', 'gf_surface_free',
           'gf_context_create', 'gf_context_set_surface', 'gf_context_set_fgcolor', 'gf_draw_begin', 'gf_draw_end',
           'gf_draw_rect', 'gf_draw_flush'}
LMGR_SYMS = {'lmgrComponentConnect', 'lmgrComponentDisconnect', 'lmgrRegisterDisplayable', 'lmgrUnregisterDisplayable',
             'lmgrGetVfb', 'lmgrUpdateVfb', 'lmgrShowDisplayables'}


def module(name, path):
    """A build script of the repository as a module (its main() is not run)."""
    spec = importlib.util.spec_from_file_location(name, path)
    m = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(m)
    return m


def transform(data):
    """copie_scr.sh's encoding (the same operation decodes)."""
    sys.path.insert(0, str(AA / 'tools'))
    from encdec_sh import transform as t  # noqa: E402
    return t(data)


def header_string(path, name):
    for line in path.read_text().splitlines():
        if line.startswith(f'#define {name}'):
            return line.split('"')[1]
    raise SystemExit(f'{name} not found in {path}')


def stick_version():
    ver = header_string(CPL / 'src/cic/cpl_paths.h', 'CPL_VERSION')
    if not re.fullmatch(r'\d{4}\.\d{1,2}\.\d{1,2}', ver):
        raise SystemExit(f'CPL_VERSION {ver!r} is not a date YYYY.M.D')
    return ver


def aa_version():
    return header_string(AA / 'src/common/aap_paths.h', 'AAP_VERSION')


def aa_builds():
    """The builds Android Auto has a profile for, as package.txt names them: each profile's name up to " (" (its own
    aa/src/plugin/iba_profiles.h, the table the menu does not read: it reads CarPlay's)."""
    text = (AA / 'src/plugin/iba_profiles.h').read_text()
    table = text[text.index('kIbaProfiles[]'):]
    names = [n.split(' (')[0] for n in re.findall(r'\{"([^"]+)"', table[:table.index('};')])]
    if not names or any(not re.fullmatch(r'[A-Za-z0-9-]+', n) for n in names):
        raise SystemExit(f'aa/src/plugin/iba_profiles.h: profile names {names} not understood')
    return names


def plain(path, **fill):
    """A text file of the repository for the stick: LF line ends, @KEY@ filled in."""
    text = path.read_text().replace('\r\n', '\n')
    for k, v in fill.items():
        text = text.replace(f'@{k}@', v)
    left = re.findall(r'@[A-Z]+@', text)
    if left:
        raise SystemExit(f'{path}: {", ".join(left)} not filled in')
    return text.encode()


def check_package(pkg_dir):
    """What the launcher needs of a package folder (pkg.sh checks the values on the CIC)."""
    pt = pkg_dir / 'package.txt'
    if not pt.is_file() or not (pkg_dir / 'install.sh').is_file():
        raise SystemExit(f'{pkg_dir}: no package.txt or install.sh')
    data = pt.read_bytes()
    keys = dict(line.split('=', 1) for line in data.decode().splitlines() if '=' in line and not line.startswith('#'))
    if b'\r' in data or not {'id', 'name', 'plugin', 'hdd'} <= keys.keys():
        raise SystemExit(f'{pt}: CR line ends, or id, name, plugin or hdd missing')
    return keys


def stage(usb, version, instmenu, parts):
    """Puts the stick together in usb from the menu and the packages' own build outputs.

    instmenu: the menu's binary. parts: {'cpl': cpl/tools/build.py's out/usb, 'aa': aa/tools/build.py's out/usb}, either
    left out. Returns the packages' package.txt values by id."""
    if usb.exists():
        shutil.rmtree(usb)
    usb.mkdir(parents=True)
    (usb / 'copie_scr.sh').write_bytes(transform(plain(IM / 'installer/copie_scr.plain.sh', VERSION=version)))
    (usb / 'VERSION').write_text(version + '\n')
    im = usb / 'INSTMENU'
    im.mkdir()
    shutil.copyfile(instmenu, im / 'instmenu')
    (im / 'pkg.sh').write_bytes(plain(IM / 'installer/pkg.sh'))
    (im / 'uninstall.sh').write_bytes(plain(IM / 'installer/uninstall.plain.sh'))
    pkgs = {}
    if 'cpl' in parts:
        src = Path(parts['cpl'])
        for f in sorted(src.iterdir()):
            if f.name in ('copie_scr.sh', 'VERSION'):
                raise SystemExit(f'{src}: {f.name} is a stick of its own (an older cpl/tools/build.py?)')
            (shutil.copytree if f.is_dir() else shutil.copyfile)(f, usb / f.name)
        pkgs['cpl'] = check_package(usb / 'CPL')
    if 'aa' in parts:
        src = Path(parts['aa'])
        # aapsplash is left out: it would draw its progress screen over the menu's (both are the layer manager's
        # displayable 300), and the menu shows Android Auto's progress itself (/tmp/aap_progress, package.txt).
        shutil.copytree(src / 'AAP', usb / 'AAP', ignore=shutil.ignore_patterns('aapsplash'))
        for name in ('AAHU.CRT', 'AAHU.KEY'):
            if (src / name).is_file():
                shutil.copyfile(src / name, usb / name)
        (usb / 'AAP/install.sh').write_bytes(plain(AA / 'installer/copie_scr.plain.sh', VERSION=aa_version()))
        (usb / 'AAP/package.txt').write_bytes(plain(IM / 'wrap/aa/package.txt', VERSION=aa_version(),
                                                    BUILDS=' '.join(aa_builds())))
        pkgs['aa'] = check_package(usb / 'AAP')
    ids = [v['id'] for v in pkgs.values()]
    if len(set(ids)) != len(ids):
        raise SystemExit(f'two packages with the same id: {ids}')
    return pkgs


def build_instmenu(cb, t, b, version):
    """The menu: links against the car's libgf.so.1 and layer manager client (stubs here), as aapsplash does."""
    stubs = b / 'stubs'
    stubs.mkdir(parents=True, exist_ok=True)
    gf = cb.stub_lib(t, stubs, 'libgf.so.1', GF_SYMS)
    lmgr = cb.stub_lib(t, stubs, 'libproject_qnxapp_collect_srvlayermanager_client.so', LMGR_SYMS)
    o = b / 'instmenu.o'
    t.run('ntosh-gcc-3.3.5', ['-m4', '-ml', '-std=gnu99', '-D_QNX_SOURCE', '-Os', '-Wall', f'-DIM_VERSION="{version}"',
                              '-I' + cb.rel(IM / 'src'), '-I' + cb.rel(CPL / 'src/plugin'),
                              '-c', cb.rel(IM / 'src/instmenu.c'), '-o', o])
    out = b / 'instmenu'
    t.run('ntosh-gcc-3.3.5', ['-m4', '-ml', o, lmgr, gf, '-o', out])
    t.run('ntosh-strip', [out])
    return out


def release_zip(usb, out, version):
    rel = out / f'cic_mmi-{version}.zip'
    private = {'MFI', 'AAHU.CRT', 'AAHU.KEY'}
    licences = [(CPL / 'LICENSE', 'LICENSE'), (REPO / 'NOTICE', 'NOTICE'),
                (AA / 'LICENSE.md', 'AAPLUGIN-LICENSE.md'), (AA / 'NOTICE.md', 'AAPLUGIN-NOTICE.md'),
                (IM / 'NOTICE.md', 'INSTMENU-NOTICE.md'),
                (REPO / 'com/wireless/realtek/LICENCE.rtlwifi-firmware.txt', 'LICENCE.rtlwifi-firmware.txt'),
                (AA / 'third_party/mbedtls/LICENSE', 'MBEDTLS-LICENSE.txt')]
    with zipfile.ZipFile(rel, 'w', zipfile.ZIP_DEFLATED) as z:
        for f in sorted(usb.rglob('*')):
            parts = f.relative_to(usb).parts
            if f.is_file() and parts[0] not in private:
                z.write(f, f.relative_to(usb).as_posix())
        for src, name in licences:
            if not src.is_file():
                raise SystemExit(f'{src} missing (git submodule update --init?)')
            z.write(src, name)
    return rel


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--out', default=str(REPO / 'out'))
    ap.add_argument('--packages', default=','.join(PACKAGES), help='the packages on the stick, of: ' + ', '.join(PACKAGES))
    ap.add_argument('--no-blob', action='store_true', help="CarPlay without the H.264 DSP blobs (cpl/tools/build.py's)")
    args = ap.parse_args()
    chosen = [p for p in args.packages.split(',') if p]
    if not chosen or any(p not in PACKAGES for p in chosen):
        raise SystemExit(f'--packages: of {", ".join(PACKAGES)}')
    out = Path(args.out).resolve()
    version = stick_version()
    parts = {}
    for p in chosen:
        print(f'== {p}', flush=True)
        script = (CPL if p == 'cpl' else AA) / 'tools/build.py'
        cmd = [sys.executable, str(script), '--out', str(out / p)] + (['--no-blob'] if p == 'cpl' and args.no_blob else [])
        if subprocess.run(cmd).returncode != 0:
            raise SystemExit(f'{p}: its build failed')
        parts[p] = out / p / 'usb'
    print('== instmenu', version, flush=True)
    cb = module('cpl_build', CPL / 'tools/build.py')
    instmenu = build_instmenu(cb, cb.Tool(), out / 'build', version)
    usb = out / 'usb'
    pkgs = stage(usb, version, instmenu, parts)
    cb.check_no_host_paths(usb, out)
    rel = release_zip(usb, out, version)
    print(f'== stick {version}: {usb}')
    for v in pkgs.values():
        print(f'  {v["id"]:5s} {v["name"]} {v.get("version", "")}')
    for f in sorted(usb.rglob('*')):
        if f.is_file():
            print(f'  {f.relative_to(usb).as_posix():32s} {f.stat().st_size:9d}')
    print(f'zip (no MFI/, no AAHU.*: copy those to the stick yourself): {rel}')


if __name__ == '__main__':
    sys.exit(main())
