# Packages: CarPlay, Android Auto, Performance and what comes next

Design for installing each feature on its own. Today, installing CarPlay also installs the Performance page, because
both are in CarPlay's plugin and in `libcicplay.so`, and the install menu knows only CarPlay and Android Auto by name.
After this, each feature is a package that the menu stick installs, updates and removes on its own.

Nothing here is built yet. [Steps](#steps) says in which order it is done and what each step needs from the car.

## Decisions

- **One package per feature.** A package has its own HmiMain plugin (or none), its own folder on the HDD and its own
  folder on the stick. Installing, updating or removing one leaves the others as they are.
- **Performance** is a package of its own and stays in BMW's **Vehicle Info** menu
  (`applicationType="VehicleInformation"`, as on `fix-freeze-leaks-logging`). CarPlay no longer carries any of it.
- **Android Auto** stays upstream's (`aa/`, unmodified): the package wraps its installer as the menu does today. It does
  not use the core, so the checks CarPlay makes for Android Auto stay (moved into the core in step 4).
- **One stick: the menu stick.** The CarPlay stick, the Android Auto stick and the CarPlay recovery stick are no longer
  built. The menu stick takes over recovery ([Without the menu](#without-the-menu)).
- **The core** (`core/`, `libcicmmi.so` on the HDD) holds what every package needs from HmiMain. It is made from code
  that is now in `cpl/`, under the same GPL-3.0; `perf/` is GPL-3.0 too. `aa/` and `com/instmenu/` keep their PolyForm
  Noncommercial licence.

## Layout

In the repository:

| Path                     | What                                                                                    |
| ------------------------ | --------------------------------------------------------------------------------------- |
| `core/`                  | `libcicmmi.so` (HDD) and the generic plugin shim (NOR flash), step 2                    |
| `cpl/`                   | the CarPlay package                                                                     |
| `perf/`                  | the Performance package, step 3                                                         |
| `aa/`                    | Android Auto as upstream has it                                                         |
| `com/instmenu/`          | the menu stick: launcher, menu, the package contract; `wrap/aa/` wraps Android Auto     |
| `tools/build_stick.py`   | builds the packages asked for and stages one menu stick                                 |

On the CIC (CarPlay's and Android Auto's paths do not change, so an update needs no migration):

| Where                                          | What                                                              |
| ---------------------------------------------- | ----------------------------------------------------------------- |
| `/mnt/EFS_RO/Hmi/data/ro/Plugins/<FOLDER>/`    | a package's plugin: `CPL`, `AAP`, `PERF`                          |
| `/mnt/hbdebug/<id>/`                           | a package's files, settings and state: `cpl`, `aap`, `perf`       |
| `/mnt/hbdebug/mmi/lib/libcicmmi.so`            | the core (step 2)                                                 |
| `/mnt/hbdebug/mmi/pkg/<id>.txt`                | the `package.txt` a package was installed with                    |

A package is installed when its plugin file is on the flash, as the menu decides today; files left on the HDD without
it do not count. `pkg/<id>.txt` only gives its version, so a CarPlay or Android Auto installed before this is still
found.

On the stick:

| Path                   | What                                                                              |
| ---------------------- | --------------------------------------------------------------------------------- |
| `copie_scr.sh`         | the launcher (encoded), the only script the CIC runs                               |
| `VERSION`              | the stick's version                                                               |
| `INSTMENU/`            | the menu (`instmenu`)                                                             |
| `CPL/`, `AAP/`, `PERF/`| one folder per package, each with its `package.txt`                               |
| `CPLSET/`, `MFI/`, ... | a package's other folders, as its installer reads them now                        |

## A package

A folder at the root of the stick with:

- `package.txt`: what the package is ([below](#packagetxt)).
- `install.sh`: installs it or brings it up to date.
- `uninstall.sh` (optional): removes it. Without one, the launcher removes the plugin's flash folder, its copies in
  `/mnt/hbuser/*/ro/Plugins/` and the package's HDD folder, as `uninstall.sh` does for both plugins today.
- `settings.txt` (optional): the switches the menu's **Config** offers ([below](#settingstxt)).

### package.txt

One `key=value` a line, `#` starts a comment. Read by the launcher in ksh, so no quoting and no spaces around `=`.

| Key        | Example                          | What                                                                                     |
| ---------- | -------------------------------- | ---------------------------------------------------------------------------------------- |
| `id`       | `cpl`                            | lower case; the name in `pkg/` and in the menu's choice                                   |
| `name`     | `Apple CarPlay`                  | the menu's text                                                                          |
| `version`  | `2026.12.22`                     | **Install**, **Update** or up to date                                                    |
| `plugin`   | `CPL/CPPlugin.so`                | under `Plugins/`: the file that means installed; its folder is the plugin's              |
| `hdd`      | `/mnt/hbdebug/cpl`               | the package's HDD folder                                                                 |
| `logs`     | `/mnt/hbdebug/cpl/logs CPLOGS`   | its logs on the CIC, and the stick folder they are moved to                               |
| `set`      | `CPLSET`                         | its settings folder on the stick (`settings.txt` writes there too)                       |
| `builds`   | `known`, or `B1107-501-1121A`    | where the menu offers it: any build the menu has a profile for, or those profiles only   |
| `requires` | `core>=1`                        | installed first; the package is refused when it is neither on the stick nor on the CIC    |
| `reboot`   | `defer` or `self`                | `defer`: asks for the one restart at the end; `self`: restarts the CIC itself, runs last |
| `progress` | `/tmp/aap_progress`              | only for a package that writes its progress to a file of its own                          |

`builds` names a profile by its name in `cpl/src/plugin/iba_profiles.h` up to the first ` (`: `B1107-501-1121A`
is the E60 LCI's profile, not `L5 B1107-501-1121A`. The menu finds the profile as it does today (`instmenu_build.h`).
Android Auto's list is the five builds of its own `aa/src/plugin/iba_profiles.h`: today the menu offers it on every
build CarPlay supports, where on the other 15 the plugin installs and then says its HmiMain is not supported.

The packages as they would be:

```
# CPL/package.txt
id=cpl
name=Apple CarPlay
plugin=CPL/CPPlugin.so
hdd=/mnt/hbdebug/cpl
logs=/mnt/hbdebug/cpl/logs CPLOGS
set=CPLSET
builds=known
reboot=defer

# AAP/package.txt (com/instmenu/wrap/aa/)
id=aa
name=Android Auto
plugin=AAP/AAPlugin.so
hdd=/mnt/hbdebug/aap
logs=/mnt/hbdebug/aap/logs AALOGS
builds=9283417A B1107-501-1121A B1107-501-1123S B1103-500-1048A B1107-501-1123B
reboot=self
progress=/tmp/aap_progress

# PERF/package.txt (step 3)
id=perf
name=Performance
plugin=PERF/PerfPlugin.so
hdd=/mnt/hbdebug/perf
logs=/mnt/hbdebug/perf/logs PERFLOGS
set=PERFSET
builds=B1107-501-1121A
requires=core>=1
reboot=defer
```

### install.sh and uninstall.sh

The launcher runs each with `ksh` and these set:

| Name            | What                                                                                              |
| --------------- | ------------------------------------------------------------------------------------------------- |
| `USB`           | `/fs/usb0`                                                                                        |
| `PKG`           | the package's folder on the stick                                                                 |
| `PKG_PROGRESS`  | a file: each step writes `<pct> <TEXT>`, or `ERR <TEXT>`, for the menu's progress bar             |
| `PKG_REBOOT`    | a file: created when the CIC has to restart. A `reboot=defer` package never restarts it itself    |
| `PKG_SKIP_LOGS` | set: the launcher has moved the logs already                                                      |

Exit 0: installed, up to date, or (uninstall) removed or nothing there. Anything else: stopped; what was done before the
error stays, and the launcher runs no further package.

These are CarPlay's `CPL_PROGRESS`, `CPL_DEFER_REBOOT` and `CPL_SKIP_LOGS` and the uninstaller's `UN_PROGRESS` and
`UN_REBOOT` under one set of names. Android Auto's installer does not read them: `progress` and `reboot=self` say what
it does instead.

### settings.txt

One switch a line: its file (in the package's `hdd` folder, and in its `set` folder on the stick), its kind, its label,
then for `pick` the values and for any kind `clears=` the files removed when it is turned on.

```
# CPL/settings.txt
autostart.off  off   Auto-open   clears=autostart.run,autostart.retry
nosvs.on       on    nosvs.on
drive.txt      pick  Drive side  0=LHD 1=RHD
```

`on`: the file there is ON. `off`: the file there is OFF. `pick`: the file holds one of the values. These are the three
switches the menu's Config has today, which it now has written into its code.

## The menu stick

1. The launcher finds every `*/package.txt` on the stick, looks which packages are on the CIC, and gives the menu the
   list.
2. The menu shows, under the stick's version and whether `REMOTE_HMI` is aktiv:
   - **Install all** (**Update all** when all are there), when the stick carries more than one package for this CIC;
   - **Install** or **Update** *name*, for each package on the stick;
   - **Uninstall** *name*, for each package on the CIC (it asks once more);
   - **Config**: the switches of each package that is on the CIC or on the stick, and **Extract FS0**;
   - **Close**.

   A package whose `builds` does not name this CIC's build shows **Not for this CIC** and cannot be chosen. On a build
   the menu has no profile for, only **Extract FS0** and **Close** are offered, as today.
3. The launcher moves the logs of every package on the CIC to the stick (its `logs`), as it does now for CarPlay and
   Android Auto, while the menu is up.
4. It runs what was chosen: a package's `requires` first, `reboot=self` last, the others in the order of the stick.
   One that stops stops the rest. The CIC restarts once at the end if any asked for it, as it does now.
5. After a successful install, its `package.txt` goes to `/mnt/hbdebug/mmi/pkg/`; after an uninstall, it is removed.

### Without the menu

The menu needs the iDrive controller, which it reads from HmiMain's memory. If a plugin makes HmiMain fail at start,
there is no menu. `REMOVE.TXT` at the root of the stick, with one package `id` a line, makes the launcher uninstall
those packages without showing the menu, and nothing else, then restart the CIC. This replaces `cic_cpl-recovery.zip`.

## The core

Step 2 moves out of `cpl/src/plugin/cpl_hmi.cpp` and `CPPlugin.cpp` what is not CarPlay's:

- the HmiMain build profiles and their fingerprints, and the code that finds HmiMain's functions
  (`iba_profiles.h`, `iba_firmware.h`, `hsct_resolve.h`, the scanners);
- running a call on HmiMain's HMI thread (`iba_marshal.h`, the ProcUnit captured at create);
- page texts as UTF-16, gauges, checkboxes, `mmi.language`;
- the car's signals (the proxies and HmiMain code the Performance page and dark mode use) and the GPS;
- a timer thread for packages' periodic work, logging, settings files.

Step 4 adds HmiMain's key, hardkey and TEL/NAV hooks, with handlers registered by the packages, and gives the DSP, the
video layer and the audio connections to one package at a time, with today's checks for Android Auto.

Each package plugin on the flash is a copy of one generic shim, built with its own soname. It loads the package's
library from the HDD and passes it HmiMain's actions, focus events, keys and data updates; the library answers through
the shim's `ui` and `trigger_event`, as CPPlugin and `libcicplay.so` do now (`cpl_hmi_api.h`, made generic). Every
plugin is loaded into HmiMain's one process, so the core is loaded once, whichever package loads it first.

## The Performance package

Step 3 moves:

- the Vehicle Info `pluginApp` from `CPPlugin.xml` to `perf/src/PerfPlugin.xml`, with its IDs as they are;
- its code (`car_data.h`, `car_sigs_1121a.h`, `car_survey_1121a.h`, `gforce.h`, `gforce_circle.h`, `launch_timer.h`,
  `quarter_mile.h`, `brake_test.h`, `performance.h`, `speed_chart.h`, `tires.h`, `png_out.h` and their part of
  `cpl_hmi.cpp`) to `perf/src/`;
- the tire history from `/mnt/hbdebug/cpl/state/tires.txt` to `/mnt/hbdebug/perf/`, at its first install;
- `carsurvey.on` from `CPLSET/` to `PERFSET/`.

What the page now gets from CarPlay (the GPS for the top speed and 60-0 with the page closed, the tire pressures read
while CarPlay's display runs) comes from the core. Opening the page loads the Performance library and the core, not
`libcicplay.so`.

## IDs

Every ID in today's XMLs keeps its number. The plugins' numbers do not overlap now; it is not known whether HmiMain
would mind if they did. New IDs come from the package's block: CarPlay 1000-1999, Performance 2000-2999, the next
package 3000-3999. Android Auto's (3-245) are upstream's.

## Steps

Each step ships on its own, and the plugins in the car work the same after it until the step that changes them.

1. **The package contract and the menu stick**: launcher, menu, `pkg/`, `REMOVE.TXT`, `tools/build_stick.py`;
   CarPlay's installer on the `PKG_*` names; Android Auto wrapped. The plugins are not changed.
   Car: install, update, uninstall, Config and `REMOVE.TXT` on one CIC, with CarPlay installed before and without.
2. **The core**, out of `cpl/`, once `fix-freeze-leaks-logging` is in `main`. CarPlay does the same as before.
3. **The Performance package.** Car, first: whether a plugin other than CPPlugin can have a Vehicle Info entry.
4. **Hooks and shared hardware in the core**, CarPlay moved onto it.

## To find out in the car

| What                                                                                     | Needed for |
| ---------------------------------------------------------------------------------------- | ---------- |
| A plugin of its own (not a second `pluginApp` in CPPlugin) gets a Vehicle Info entry      | step 3     |
| Whether IDs are per plugin or shared: the same test plugin, with one page number CarPlay also has | the ID blocks |
| Free space on `/mnt/EFS_RO`, and the shim's size                                         | step 3     |
| Two plugins loading the same HDD library get one copy of it                              | step 2     |
