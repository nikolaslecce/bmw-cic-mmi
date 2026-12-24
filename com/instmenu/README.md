# instmenu: the install stick

The one stick that installs, updates and removes the packages: CarPlay, Android Auto, and the ones to come
([`docs/PACKAGES.md`](../../docs/PACKAGES.md)). When it is plugged into the running CIC, a menu comes up on the screen:
turn the iDrive knob to choose, and press to confirm. A progress bar follows each package's install, then the CIC
restarts once.

The main menu has:

- **Install all** (**Update all** when they are all on the CIC), when two or more of the stick's packages are for this
  CIC;
- **Install** or **Update** *name*, for each package on the stick;
- **Uninstall** *name*, for each package on the CIC. It asks once more, then removes that package (flash and hard disk,
  with its settings and pairing) and restarts the CIC; the others stay. Logs not yet on the stick are saved to
  `UNINSTALL/<id>/` first. When the rows do not all fit, one row **Uninstall...** opens their list;
- **Config** and **Close**.

A package is on the CIC when its plugin file is on the flash (`Plugins/<folder>/`); files left on the hard disk alone do
not count. **Update** runs the package's installer, which replaces only the files that differ.

Under the title the menu shows the stick's version and **CIC Supported** when the CIC's own `codingtool` reads
`REMOTE_HMI` aktiv (HmiMain loads plugins only then), else **CIC Unsupported** (another value, or no answer from
`codingtool`). The menu only reads the coding; code the CIC as the main README says.

The menu also checks the running HmiMain against the builds it has a profile for (CarPlay's,
`cpl/src/plugin/iba_profiles.h`, their code fingerprints read from HmiMain). On a build that is not among them the menu
offers only **Extract FS0** (its flash copy is what adding the build takes, see CarPlay's README) and **Close**, under
**CIC Unsupported**. A package names the builds it is for (`builds` in its `package.txt`): CarPlay every build the menu
knows, Android Auto the five of its own profiles. On another build its row says **not for this CIC**.

**Config** offers the switches of each package on the CIC or on the stick (its `settings.txt`), and **Extract FS0**.
CarPlay's:

- **Auto-open: ON / OFF**: `autostart.off` in `/mnt/hbdebug/cpl` (turning it on also clears a stale `autostart.run`
  crash marker and `autostart.retry`).
- **nosvs.on: ON / OFF**: `nosvs.on`.
- **Drive side: LHD / RHD**: `drive.txt` (`0` LHD, `1` RHD), the side CarPlay tells the phone the driver sits on.

Each switch is mirrored in the package's settings folder on the stick (`CPLSET/`), whose copy the next install puts on
the CIC. The switches apply from the next CIC start: **Close** after changing one on the CIC asks **Restart now** or
**Later**. Before a package is installed they are set on the stick only, and its install takes them (no restart of its
own); **Close** with nothing changed just says so.

**Extract FS0** makes a raw copy of `/dev/fs0` to `CICVER/` on the stick (no restart).

Every text the menu shows, but the packages' names and their switches' labels, is in `src/instmenu_text.h`.

Nothing of the menu is installed. While it is on screen the BMW screen behind it does not react to the knob or the
buttons around it; the knob goes back to normal when the menu closes, and at the latest when the CIC restarts. If the
menu cannot find the iDrive controller, it says so and installs nothing.

## Without the menu: REMOVE.TXT

The menu reads the iDrive controller from HmiMain's memory, so a CIC whose HmiMain does not start gets no menu. A file
`REMOVE.TXT` at the root of the stick, with one package id a line (`cpl`, `aa`), makes the stick uninstall those
packages, with no menu and nothing else, and restart the CIC if anything was removed. Take it off the stick afterwards
(on a CIC with nothing left to remove it does nothing).

## Use

Copy the stick's files (`out/usb/` of `tools/build_stick.py`, or the release zip) to the root of a FAT32 stick. Plug it
into the glove box USB port after the CIC has fully started.

Reports on the stick: `INSTALL.TXT` (the launcher: what it found, ran and removed), `INSTMENU.TXT` (the menu), and each
package's own installer's (`CPLINSTALL.TXT`, `AAINSTALL.TXT`). The packages' logs are moved from the CIC to the stick
while the menu is up: CarPlay's to `CPLOGS/<n>/` (with the system log and BMW's crash dumps), Android Auto's to
`AALOGS/`.

## Build and test

`python3 tools/build_stick.py` (at the repository's root) builds the packages and the menu and puts the stick together;
its docstring says what it needs. `com/instmenu/test/run.sh` runs the stick's tests on a Linux PC, without the QNX
toolchain or a CIC: the scripts and the package code (`src/instmenu_pkg.h`), the menu compiled against stand-in QNX
headers, and the stick end to end in a namespace whose `/fs/usb0`, `/mnt/EFS_RO` and `/mnt/hbdebug` are folders.

| File                            | On the stick              | What                                                              |
| ------------------------------- | ------------------------- | ----------------------------------------------------------------- |
| `installer/copie_scr.plain.sh`  | `copie_scr.sh` (encoded)  | the launcher                                                      |
| `installer/pkg.sh`              | `INSTMENU/pkg.sh`         | reads and checks a `package.txt`                                  |
| `installer/uninstall.plain.sh`  | `INSTMENU/uninstall.sh`   | the default uninstall                                             |
| `src/`                          | `INSTMENU/instmenu`       | the menu                                                          |
| `wrap/aa/package.txt`           | `AAP/package.txt`         | Android Auto's package, around its own installer (`AAP/install.sh`) |

Licence: PolyForm Noncommercial 1.0.0 (`LICENSE.md`, `NOTICE.md`).
