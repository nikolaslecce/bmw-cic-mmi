# cpl: CarPlay for the BMW CIC

CPPlugin and libcicplay: wired and wireless Apple CarPlay on the CIC HIGH head unit (QNX 6.3.2, SH4), with its
installer and the stick's settings. It is installed by its own USB stick and leaves Android Auto (`../aa/`) alone.

## Getting the sources

```
git clone --recurse-submodules <this repo>      # or, after a plain clone: git submodule update --init --recursive
```

The build uses mbed TLS from `aa/third_party/mbedtls`, FAAD2, lwIP and Monocypher from `cpl/third_party/` (all git
submodules), the c64avc decoder from `com/c64avc/` and the RTL8821CU firmware from `com/wireless/realtek/`.

## What you need

- **QNX Momentics 6.3.0 SP3**, its SH4 GNU tools (`ntosh-gcc-3.3.5` ...): `QNX_HOST` / `QNX_TARGET` point at it.
- **TI C6000 code generation tools 7.4.24** (the last release for the plain C64x): `TI_CGT` points at it.
- Python 3.9+, and Pillow for `cpl/tools/make_oem_icon.py`.
- An **MFi identity** (`certificate.p7b`, `identity.pk8`) in a directory of your own, outside the repo: `MFI_DIR`.
  Without it the stick is built without `MFI/`.

## Building the stick

From the repository's root:

```bash
python3 cpl/tools/make_oem_icon.py --out /path/to/icons      # once: the CarPlay OEM exit icons
QNX_HOST=... QNX_TARGET=... TI_CGT=... DSP_BUILD=/path/to/dsp-build \
MFI_DIR=/path/to/mfi ICONS_DIR=/path/to/icons \
    python3 cpl/tools/build.py --out /path/to/out
```

The stick is `out/usb/` (copy its contents to the root of a FAT32 stick); `out/cic_cpl-<version>.zip` is the same
without the MFi identity, and `out/cic_cpl-recovery.zip` is a stick that uninstalls CarPlay. `--no-blob` builds
without the DSP decoder blobs (the TI tools are then not needed).

## Supported HmiMain builds

| HmiMain build                             | Date       | DSP image | Status |
| ----------------------------------------- | ---------- | --------- | ------ |
| `CIC_L6_Release B0903-500-0846A` Build 43 | 2008/11/10 | 2021600   | ❌     |
| `CIC_L6_Release B1003-500-0947B` Build 51 | 2009/11/13 | 2026684   | 🟡     |
| `CIC_L6_1009 B1009-500-1019C` Build 91    | 2010/05/06 | 2356132   | ✅     |
| `CIC_L6_1009 B1009-500-1023AJ` Build 100  | 2010/06/09 | 2356132   | 🟡     |
| `CIC_L6_1009 B1009-500-1023B` Build 103   | 2010/06/14 | 2362232   | 🟡     |
| `CIC_L6_1009 B1009-500-1023BJ` Build 106  | 2010/07/01 | 2356132   | 🟡     |
| `CIC_L6_1009 B1009-500-1023C` Build 107   | 2010/07/01 | 2362340   | 🟡     |
| `CIC_L6_1103 B1103-500-1048A` Build 43    | 2010/11/26 | 2363004   | ✅     |
| `CIC_L6_1103 B1103-500-1049A` Build 44    | 2010/12/03 | 2363004   | 🟡     |
| `CIC_L6_1107 B1107-501-1121A` Build 11    | 2011/05/20 | 2363004   | ✅     |
| `CIC_L6_1107 B1107-501-1123B` Build 14    | 2011/06/06 | 2363004   | ✅     |
| `CIC_L6_1107 B1107-501-1123C` Build 15    | 2011/07/12 | 2363004   | 🟡     |
| `CIC_L6_1107 B1107-501-1123I` Build 23    | 2011/08/31 | 2363004   | 🟡     |
| `CIC_L6_1107 B1107-501-1123L` Build 32    | 2011/10/21 | 2363004   | 🟡     |
| `CIC_L6_1107 B1107-501-1123Q` Build 41    | 2012/01/12 | 2363004   | 🟡     |
| `CIC_L6_1107 B1107-501-1123S` Build 46    | 2012/04/05 | 2363004   | ✅     |
| `CIC_L6_1203 B1203-490-1135A` Build 68    | 2011/08/31 | 2363004   | 🟡     |
| `CIC_L6_1203 B1203-490-1143A` Build 72    | 2011/10/21 | 2363004   | 🟡     |
| `CIC_L6_1203 B1203-490-1215A` Build 105   | 2012/04/05 | 2363004   | 🟡     |
| `CIC_L5_1107 B1107-501-1121A` Build 12    | 2011/05/20 | 2363004   | 🟡     |
| `CIC_L5_1203 B1203-490-1207A` Build 77    | 2012/02/09 | 2363004   | 🟡     |

✅ supported, tested in a car · 🟡 supported, not tested in a car · ❌ not supported: update the CIC's software to a
supported build first

If your HmiMain or DSP image is not listed:

1. Plug the install stick (`com/instmenu`) into the running CIC and choose **Extract FS0** (on the main menu when
   the HmiMain build is not supported, else under **Config**). It changes nothing on the CIC and writes
   `CICVER/fs0.img` (raw copy of `/dev/fs0`) and the CIC's version files to `CICVER/` on the stick.
2. On a PC, extract `HmiMain` and `dvd_dm642.bin` from the dump:

   ```bash
   python3 cpl/tools/extract_fs0.py CICVER/fs0.img
   ```

3. Open an issue with `HmiMain`, `dvd_dm642.bin`, `CICVER/L6Version.txt`, `INSTMENU.TXT`, and your `plugin.log`. Do not share `fs0.img` itself:
   it contains private vehicle and owner data.

## Wireless

Wireless CarPlay needs a USB Wi-Fi + Bluetooth dongle with the Realtek **RTL8821CU** chip. Tested: TP-Link Archer
T2UB Nano. Other RTL8821CU Wi-Fi + Bluetooth dongles should work but are untested. Dongles with other Realtek chips
(RTL8811CU, RTL8812BU, RTL8188 and so on) are not supported.

## Connect bar

The bar above the status line on the CarPlay page fills as a connect goes through its steps (waiting for the iPhone,
over Wi-Fi Bluetooth and Wi-Fi, connected, verified, setting up, then auto-open's picture steps) and is empty when all
is good: CarPlay running, stopped, or a session that ended after it ran. A connect that fails before CarPlay ran keeps
the bar where it stopped, beside the status line's reason, until the next connect starts.

## Settings page

**Settings**, under the settings line on the CarPlay page, opens a page of its own (BACK returns to the CarPlay page).
Its first three are checkboxes, ticked while the setting is on; pressing one turns it over. The fourth opens the Dark
mode page (below):

- **Radio with CarPlay** (`CPLSET/keeppic.on`): another audio source picked in the CIC (RADIO, ...) while CarPlay
  plays no longer closes CarPlay. Its picture stays (hidden while the CIC shows its own screens) over the other
  source's sound and the phone's media is paused; MEDIA on the CarPlay page brings CarPlay's sound back.
- **NAV opens CarPlay** (`nav_outside` in `CPLSET/buttons.txt`, `maps` or `stock`): see below.
- **CIC messages** (`CPLSET/popups.on`): the CIC's popups over a full-screen CarPlay, from the next time CarPlay is
  shown: see [CIC messages over CarPlay](#cic-messages-over-carplay).
- **Dark mode**: see [Dark mode](#dark-mode).

They write the same files the stick sets, so a stick install sets them again from the stick: put `keeppic.on` and
`popups.on` in `CPLSET/` and `nav_outside=maps` in `buttons.txt` to keep them on.

### Buttons, Display and Advanced

Under Dark mode the Settings page has three more buttons, each opening a page of menus (BACK goes up one page). Each
setting shows its value, and the line under the buttons says when a change applies:

| Page | Its pages | What a press does | File | Applies |
|------|-----------|-------------------|------|---------|
| **Buttons** | **iDrive keys**: MENU, OPTION, MEDIA, RADIO, TEL, NAV, BACK, \|<< >>\| | sets the key's next action (e.g. MENU: CarPlay Home → CIC menu → BMW) | `buttons.txt` | next Connect |
| | **Steering wheel**: voice, phone, skip buttons, scroll wheel (turned, pushed, held), wheel direction; phone list (a checkbox) | the same | `buttons.txt` | next Connect |
| | **NAV outside CarPlay**: BMW navigation, CarPlay Maps, Now Playing, Phone, Music | picks one (`nav_outside`) | `buttons.txt` | at once |
| **Display** | **Frame rate**: 10, 15, 20, 25, 30 fps | picks one | `maxfps.txt` | next Connect |
| | **Driver's side**: left-hand, right-hand drive | picks one | `drive.txt` | next Connect |
| **Advanced** | **About**: version, HmiMain build, certificate, name on the iPhone, CIC language | reads them again | — | — |
| | **Diagnostics**: CarPlay, picture, sound, call, auto-open, how the last session ended | reads them again | — | — |
| | **Workarounds**: call audio fix, car data survey (checkboxes) | on / off | `nosvs.on`, `carsurvey.on` | next CIC start / Performance page |
| | **Log level**: Info, Debugging | turns it over | `loglevel.txt` (`info` or `debug`) | at once |
| | **Log size limit**: 1, 5, 10, 20 MB | the next size | `logsize.txt` (the number) | at once |
| | **Buttons to defaults** | the second press within 8 s puts `buttons.txt` aside as `buttons.txt.bak` | `buttons.txt` | next Connect |

A checkbox's tick needs HmiMain's `PluginApp::updateModel(unsigned, bool)`. On a build without it, the checkboxes say
"on" or "off" after their name instead (the log says so once).

A key only offers the actions `buttons.txt` allows for it. A press that would leave CarPlay with no key back to the CIC
(MENU not BMW's own and no key set to the CIC menu) skips that action, and the line says "One key must lead to the CIC
menu" (the key stays as it is when no other action is left). An action set in `buttons.txt` that the menu doesn't list (e.g. `tel=mute`) is shown by its
file name, and the next press moves to the first action in the menu's list. Changing one key rewrites only that key's
line, so comments and the other keys are kept.

These pages write the stick's files too, so a stick install replaces them: `buttons.txt`, `drive.txt`, `loglevel.txt` and
`logsize.txt` when the stick has them, `maxfps.txt`, `nosvs.on` and `carsurvey.on` as the stick says (`switches.list`). To keep "Buttons to defaults",
take `buttons.txt` off the stick. To undo it, rename `buttons.txt.bak` back.

### Logs

Nothing is logged unless logging is on (`CPLSET/logs.on`, or **Logging** on the CarPlay page). Then:

- **Info** (the default) logs what happens. The plugin's lines go through a buffer, so the CIC's screen never waits for the
  hard disk.
- **Debugging** adds the detailed lines and, from the next Connect, 2 s of the DSP's own messages every minute. Each
  `plugin.log` line is on the disk before CarPlay goes on, so the last one before a crash is there. Use it to look for a
  fault, then go back to Info.
- **Log size limit** (5 MB by default) is for `cicplay.log`, `plugin.log`, `cicaalive.log` and `auxsrc.log` together. A full
  log becomes `<name>.old` (the one before it is deleted) and a new one begins, so the newest lines are always there. A
  smaller limit counts as soon as a log is written to again; for `cicaalive.log` from the next Connect. The small process and
  system lists written after some errors (`slog_*.txt`, `pidin_*.txt`) are not counted.

The next stick install moves all of them to `CPLOGS/` on the stick.

## Button remapping (`CPLSET/buttons.txt`)

See [`CPLSET/buttons.txt`](stick/CPLSET/buttons.txt) on the USB stick. Defaults:

- **iDrive controller** (active while CarPlay is on screen and not under camera/PDC; `tel` and `nav_outside` also outside CarPlay, below): `menu` (default `home`), `option` (`cic_home`), `media` / `cd` (`now_playing`), `radio` (`stock`), `tel` (`phone`), `nav` (`maps`), `back` (`back`), `knob` (turned: `knob`), `knob_press` (`select`), `tilt_up` / `tilt_down` / `tilt_left` / `tilt_right` (`pan`).
- **Phone list from the steering wheel**: `call_list` (default `on`). When the steering-wheel telephone button (`mfl_tel=call`) or the iDrive's TEL (`tel=phone` or `call`) opens CarPlay's Phone app, the steering-wheel skip buttons move through its list (one step a press, next = down) and the telephone button calls the highlighted entry, as the stock CIC does with its own phone list. The iDrive knob moves the same list and keeps this going. It ends when a call rings or starts, another key is used, CarPlay leaves the screen, or 10 s pass without a press; skip then changes tracks again. CarPlay does not tell the car what it shows, so only these buttons' own opening of the Phone app starts it (`call list:` in the log). `off`: skip always changes tracks.
- **TEL outside CarPlay**: while a CarPlay session runs, TEL (`tel=phone` or `call`) opens CarPlay's Phone list from any CIC screen too, as the telephone button does: CarPlay's page comes up. Without a session, under the camera or PDC, or with `tel=stock`, TEL opens the BMW phone as before; with the BMW phone already in front TEL stays BMW's.
- **NAV outside CarPlay**: `nav_outside` (default `stock`) is the NAV hardkey while a CarPlay session runs but CarPlay is not on screen (CIC menus, radio, ...): `maps`, `now_playing`, `phone` or `music` opens that CarPlay screen in place of BMW navigation; `stock` keeps BMW navigation. Inside BMW navigation NAV stays BMW's (map / menu), not under camera/PDC either, and without a session NAV is always BMW's. On the CIC's own screens HmiMain handles TEL and NAV itself: the plugin finds, in HmiMain's own code, the calls the main menu's TEL and NAV functions make to open the BMW phone and the navigation, and one hook takes only those (`CIC screens: TEL key switch=` and `NAV key switch=` in the log; a key whose calls are not found stays BMW's).
- **Steering wheel / center stack**: `mfl_voice` / `ptt` (`siri`), `mfl_tel` (`call`), `mfl_skip` (`skip`), `panel_skip` (`skip`), and on F-series wheels `mfl_wheel` / `wheel` (scroll wheel turned: `skip`, one track a flick), `mfl_wheel_press` / `wheel_press` (short push: `play_pause`), `mfl_wheel_hold` / `wheel_hold` (held 0.7 s or longer, sent on the release: `stock`, nothing).
- **Two-way inputs** (`mfl_skip`, `panel_skip`, `mfl_wheel`, `knob`) take `skip`, `knob` (CarPlay's knob, to scroll through lists and icons) or `stock`. `mfl_wheel_inverted=1` (default `0`) turns the scroll wheel the other way round (`skip`: up = next, down = previous; `knob`: the knob turns the other way); `mfl_wheel_up` / `mfl_wheel_down` set on their own are not swapped. Each direction can also have a single action of its own: `mfl_skip_next`, `mfl_skip_prev`, `panel_skip_next`, `panel_skip_prev`, `mfl_wheel_up`, `mfl_wheel_down`, `knob_left`, `knob_right`.
- **Single actions**: `stock` (pass through to CIC; nothing at all for `back`, `knob`, `knob_press`, `tilt_*`, `mfl_wheel_hold` and for one direction of an input CarPlay uses), `home`, `back`, `select` (the knob's push), `knob_left` / `knob_right` (one step), `pan` (`tilt_*` only), `cic_home` (leave CarPlay to CIC Main Menu), `maps`, `now_playing`, `phone`, `music`, `siri`, `play_pause`, `play`, `pause`, `next`, `prev`, `call` (answer/end active call even when hidden, else CarPlay Phone, from any screen while a session runs: CarPlay comes up; without a session or under the camera, the stock CIC phone), `call_only` (answer/end calls, else stock CIC), `call_accept`, `call_end`, `mute`.

The skip keys and the scroll wheel are CarPlay's alone while it can act on their actions (the car does not react to them then), and the car's otherwise: `skip` and the other media actions need CarPlay audio to be the source, `knob` and most others need CarPlay on screen.

The scroll wheel as the iDrive knob: `mfl_wheel=knob`, `mfl_wheel_press=select`, `mfl_wheel_hold=back`.

If `CHmiApplicationManager` cannot be resolved at runtime, `menu` and any `cic_home` binding stay stock CIC so you cannot be stranded without a CIC Main Menu button.

## Dark mode

**Apple CarPlay > Settings > Dark mode** sets when CarPlay is dark. A choice applies at once; only in a session that began with "Never" it applies from the next Connect. It is kept in `/mnt/hbdebug/cpl/dark.txt`, which the installer never touches.

- **Never** (default): CarPlay looks as it did without this setting.
- **With lights on**: while the dipped beam is on, also in daylight when it rains.
- **At night**: by the car's own day / night signal, which the CIC's map follows when its colours are automatic. A car that does not send it gets "With lights on".
- **Always**.

"With lights on" and "At night" need the car's signals, read so far in `B1107-501-1123B` and `B1107-501-1121A` (the same code 0x24 bytes lower) only; elsewhere only "Always" acts. The line under the choices shows what the car says now.

## Performance

**Performance**, in BMW's own **Vehicle Info** menu, shows the driving numbers while it is open (no phone or CarPlay
session needed):

- G-force: two bars, sideways and brake / accel, each with its value on the same row ("Sideways 0.12 g", "Braking
  0.25 g"). The middle of a bar is 0 g and its ends 0.5 g; the bars move four times a second (`g-force:` lines in
  `plugin.log`)
- Speed, gear and the top speed so far, once a second
- Peak g, sideways and braking. A peak needs two readings in a row, so a single jolt does not count
- The last 0-60 mph and quarter-mile times and the last 60-0 mph braking distance (feet, or metres when the car shows
  km), each with the best so far. Each of these three rows is hidden until there is a number for it. A time needs a full
  second stopped and then moving off with the page open

The row **G-force circle** opens the same as a dot in a circle: the outer ring is 0.5 g, the inner one 0.25 g, and the dot
is above the middle speeding up, below it braking and right of it in a left turn (`gforce_circle.h`, `png_out.h`).

The row **Tire pressures** opens a chart (the CIC's own) with three bars a tire: about a week ago (the newest drive 5 to 21
days old), the last drive, and now. A tire losing air steps down while the others stand. The car sends the values
only after a few minutes of driving; until then the numbers are the last drive's, and the line on top says so. The scale
(0.025 bar a unit, shown in psi) and the order of the wheels are taken, not proven: compare them with a gauge once. The
values are read while one of these pages is open and while CarPlay's display runs, and kept for up to 16 drives in
`state/tires.txt` (`tires.h`, `tires:` lines in `plugin.log`).

The row **Speed chart** opens the last 80 seconds in mph, a bar every 5 seconds; the newest one follows the speed
(`speed_chart.h`).

Peaks, best times and top speed are kept until the CIC restarts. The g-force and peaks are read only while the page is
open. The timers, the top speed and the braking distance use the wheels' speed while the page is open; the top speed and
the braking distance also go on with the page closed, from the GPS speed (which the plugin has only once a CarPlay
session has run). An iPhone plugged in while the page is open starts CarPlay (Auto-open) once the page is left.

Speed and gear are taken the way BMW's own Car Data Service in HmiMain takes them (the same signal, field and scaling),
in the distance unit set on the CIC; where the CIC's own unit setting does not come, in the unit of the on-board
computer's average speed. A reading the car does not send shows "--", and the rest keeps updating. Only HmiMain's own
requests for these values are sent (and, where HmiMain did not do it itself, its own call that lets them in); nothing is
hooked and nothing is written to the car. The chassis number and the location are never read.

So far only `B1107-501-1121A`; on any other HmiMain, or if any code it calls differs, every line shows "--"
(`car data ready=0` in `plugin.log`). With logging on, `plugin.log` gets `car data ready=1 (signals 5 of 5)`, the
first value of each reading with its raw value and signal, and once per page open, 10 s after it opened, `car data: no
value from …` for each reading still missing and, for each signal without a value, why (its proxy not connected, not
attached, or asked with no answer); a proxy that is not connected is logged with which check failed.

**Survey (test switch).** With `carsurvey.on` in `CPLSET/` (installed as `carsurvey.on` beside the binaries), the page
also reads, while it is open, the vehicle, climate and cluster signals HmiMain has beyond these
(`car_survey_1121a.h`, generated from HmiMain with `bmw-cic-mmi-notes/tools/gen_car_survey.py`: no chassis number,
location, emergency or remote functions, no commands or requests), the same way: HmiMain's own requests only, at most
8 a second. `plugin.log` gets each one's bytes from +112 the first time it has a value (`car survey: Vehicle.CBattery =
…`), changes at most every 3 s and 40 times per page open, and 30 s after opening which signals had a value and why
the rest did not. It is for finding which other readings this car sends; the page itself shows the same lines.

## CIC messages over CarPlay

An empty file `popups.on` in `CPLSET/` on the stick lets the CIC's own popups (Check Control messages, "Ignition
switched on!", an incoming call) show over CarPlay. It is a switch: the installer copies it to
`/mnt/hbdebug/cpl/` and removes it from there when the stick no longer has it. Off by default. While it is on and a
CarPlay session is on screen:

- HmiMain's menu layer stays shown above the CarPlay picture, so its popups draw over it.
- Page 410 is put in the stock TerminalUI's whole-screen mode (`TERMINALUI_FULLSCREEN`, RHMI property 13 of the
  terminalUI component), so HmiMain draws no left column, title, status bar or split-screen tab around it.
- In that mode the stock TerminalUI background (`CPeerL6ToolTUIBackground`) would draw two side panels over CarPlay.
  The plugin hooks that class's vtable in HmiMain's writable data (no code is patched) so that it neither loads nor
  paints them. HmiMain calls these methods through the class's second base, so both parts of the vtable group are
  hooked; before writing, the plugin checks every entry and the thunks' targets, and leaves everything as it is if
  one does not match. Tried in a car on B1107-501-1121A; the layout is the same in B1107-501-1123C, B1107-501-1123S,
  B1203-490-1135A and B1203-490-1215A.
- MENU then reaches the page too and does what `buttons.txt` says (default `home`); `option` (`cic_home`) leaves.

Known: the picture may flicker once just after it appears. Off, none of this runs and nothing of HmiMain is hooked.

With or without `popups.on`, HmiMain's own screen lists are not passed on while the CarPlay picture is up (camera and
video lists still are): each one garbled the picture for a frame or two before the plugin's list was put back, which
it would have been anyway (`HmiMain's list of N not shown` in `cicplay.log`).

## Languages

The CarPlay page follows the language set on the CIC: the button labels, the settings line under them and the status
line are shown in English, German, French, Italian, Spanish, Dutch, Portuguese or Polish (any other language: English).
CPPlugin.so reads the CIC's RHMI data model `mmi.language` the same way it reads `vehicle.location`, so no HmiMain
addresses are involved and every supported build gets it; a language change shows up while the page is open. It asks for
the value when the page opens and on Connect, until the CIC has sent it once. Texts go to the CIC as UTF-16, so accents
and Polish letters come out right (should HmiMain lack the functions for that, as Latin-1, with the Polish letters
written without their accents).

The English texts are in `src/cic/cpl_messages.h`, their translations in `src/cic/cpl_i18n.h`. CPPlugin.so (NOR flash)
holds only the button labels and the settings words; every other text is translated by libcicplay.so, so a status
shown before libcicplay.so is loaded (for example "Corrupt Install") stays English. `plugin.log` is always English and
records the CIC's language number (`mmi.language=`).

## Android Auto on the same CIC

CarPlay and Android Auto (`../aa/`, installed by its own stick) can be used one after the other without a CIC reboot.
Only CarPlay does anything for this; Android Auto is used as it is. Each plugin links its own patched DSP image over
the car's `dvd_dm642.bin` (a link in RAM, `dspload on`), and both hook the same steering-wheel keys.

- **DSP image.** CarPlay's `dspload on` removes Android Auto's link before it links its own image (the DSP is then
  rebooted, as in the first session of a boot). When Android Auto is installed (`/mnt/hbdebug/aap/dvd_dm642_aa.bin`
  exists), every CarPlay session removes its own link when it ends (`dspload release`, no DSP reboot), because
  Android Auto's `dspload on` links only over the stock image. So with both installed, each CarPlay session starts
  with a DSP reboot; with CarPlay alone the link stays for the whole boot, as before.
- **Steering-wheel keys.** CarPlay hooks its keys when a session starts and gives them back when it ends; Android
  Auto hooks the skip keys and the voice key at its first Connect of a boot and keeps them. A CarPlay session that
  finds Android Auto's hook goes in front of it: what CarPlay does not take goes on to Android Auto's hook (which
  gives it to the CIC), and at the end of the session the key goes back to Android Auto's hook. For the voice key
  CarPlay needs the CIC's own handler, which it remembers in `/mnt/hbdebug/cpl/ptt_stock.bin`: CPPlugin.so reads it
  when it is loaded at boot (before Android Auto's autoconnect can hook the key) and any session that finds it free
  writes it too.
- **Video and the stop file.** CarPlay has its own ring `/cpl_live` and stop file `/dev/shmem/cpl.live.stop`; Android
  Auto's `/cicaa_live` is only looked at. CarPlay does not start its `cicaalive` or relink the DSP while Android Auto's
  `cicaalive` reads `/cicaa_live`.

Known limitations (Android Auto itself does not check for CarPlay):

- Do not start Android Auto while a CarPlay session runs (e.g. wireless CarPlay and an Android phone plugged in):
  Android Auto would find CarPlay's DSP link and the video route in use. End the CarPlay session first (Disconnect, or
  the phone gone).
- If Android Auto's first Connect of a boot falls inside a CarPlay session, Android Auto has no steering-wheel keys
  until the next CIC reboot (it tries to hook them only once).
- The voice key goes to Siri while Android Auto's hook is in the entry only if the CIC's handler is remembered
  (normally from the boot itself, see above; `plugin.log`: `voice key: HmiMain's handler remembered`). If it is not,
  the voice key starts BMW voice control during CarPlay in that boot. The skip keys do not need this.

## Troubleshooting

- **No call or Siri audio (voice connection refused):** Create an empty file named `nosvs.on` inside `CPLSET/` on the USB stick
  and reinstall.

## Licence

GPL-3.0 (`LICENSE`), except `src/dsp/` (cicaalive and dspload, AAPlugin's code with our changes: PolyForm
Noncommercial 1.0.0, `src/dsp/LICENSE.md`). The third-party components are in `../NOTICE`.

## References

- [DiPlay](https://github.com/shihabal3amri/DiPlay) (GPL-3.0): CarPlay for BYD Android head units. The AirPlay
  pairing (`src/airplay/ap_pairing.c`, `ap_crypto.c`), the timing channel (`ap_ntp.c`), the audio streams
  (`ap_audio.c`), the receiver identity (`ap_identity.c`) and the local MFi authentication (`src/mfi/mfi_local.c`)
  follow its implementation.
