/* Every text CarPlay shows on the CIC's screen, in one place to edit. Shared by
 * CPPlugin (src/plugin) and libcicplay (src/cic, src/net). The status line on
 * the CarPlay page joins up to five of them with " | ": libcicplay's status,
 * the display's message, then the voice, camera and sound notes.
 *
 * Only change the text between the quotes, and keep each %s (the code fills
 * it in). The display's messages are also written to plugin.log as they are.
 * Texts marked "compared" are matched by the code against the same define, so
 * editing them is safe.
 *
 * These English texts are also the keys of the translations in cpl_i18n.h: a
 * text edited here is shown in English until its row there is edited too. */
#ifndef CPL_MESSAGES_H
#define CPL_MESSAGES_H

/* ---- Page buttons (the same English as text= in CPPlugin.xml) ---- */
#define CPL_MSG_BTN_CONNECT "Connect"
#define CPL_MSG_BTN_DISCONNECT "Disconnect"
#define CPL_MSG_BTN_AUTO "Auto-open"
#define CPL_MSG_BTN_LOGS "Logging"
/* The Settings button under the settings line opens the Settings page (CPPlugin.xml state 30) with the settings buttons
 * (the same English as text= in CPPlugin.xml); libcicplay adds ": on" or ": off" (CPL_MSG_SET_ON / _OFF). */
#define CPL_MSG_BTN_SETTINGS "Settings"
#define CPL_MSG_BTN_KEEPPIC "Radio with CarPlay"      /* another audio source keeps CarPlay's picture (keeppic.on) */
#define CPL_MSG_BTN_POPUPS "CIC messages"            /* the CIC's popups over a full-screen CarPlay (popups.on) */
#define CPL_MSG_BTN_NAV_OUTSIDE "NAV opens CarPlay"   /* NAV outside CarPlay opens CarPlay Maps (buttons.txt nav_outside) */

/* ---- Connect ---- */
#define CPL_MSG_UNSUPPORTED_VERSION "Unsupported Version" /* no profile */
#define CPL_MSG_CONNECT_USB "Connect iPhone via USB"
#define CPL_MSG_CONNECT_AUTO "Starting CarPlay..."
#define CPL_MSG_ALREADY_RUNNING "Already running"
#define CPL_MSG_START_ERROR "CarPlay failed to start"
#define CPL_MSG_THREAD_ERROR "Thread error"
#define CPL_MSG_CLOSING_WAIT "Closing..."
#define CPL_MSG_CLOSING_LIVE "Closing..."
#define CPL_MSG_CLOSING_AUDIO "Closing..."
#define CPL_MSG_CLOSING "Closing..."
#define CPL_MSG_LIB_MISSING "Corrupt Install"
#define CPL_MSG_LIB_LOAD_FAILED "Corrupt Install"
#define CPL_MSG_LIB_INCOMPATIBLE "Unsupported Install"
#define CPL_MSG_DSP_LINK_FAILED "Video link failed"
#define CPL_MSG_LOGS_OFF "Logs OFF"
#define CPL_MSG_LOGS_ON "Logs ON"

/* ---- Settings line (under the buttons): "Auto:on Log:on" ---- */
#define CPL_MSG_SET_AUTO "Auto:"
#define CPL_MSG_SET_LOG " Log:"
#define CPL_MSG_SET_ON "on"
#define CPL_MSG_SET_OFF "off"
#define CPL_MSG_AUTO_WAIT "wait"   /* auto-open starting */
#define CPL_MSG_AUTO_CRASH "crash" /* crashed during an auto start */
#define CPL_MSG_AUTO_NO_HMI "noHMI" /* HmiMain not supported */
#define CPL_MSG_AUTO_NO_USB "noUSB" /* no USB watch */
#define CPL_MSG_AUTO_PAUSE "pause" /* paused: starts failed */
/* Not a text: room for the longest settings line, from the texts above. */
#define CPL_SETTINGS_LINE_MAX                                                  \
  (sizeof(CPL_MSG_SET_AUTO) + sizeof(CPL_MSG_AUTO_WAIT) +                      \
   sizeof(CPL_MSG_SET_ON) + sizeof(CPL_MSG_SET_OFF) +                          \
   sizeof(CPL_MSG_AUTO_CRASH) + sizeof(CPL_MSG_AUTO_NO_HMI) +                  \
   sizeof(CPL_MSG_AUTO_NO_USB) + sizeof(CPL_MSG_AUTO_PAUSE) +                  \
   sizeof(CPL_MSG_SET_LOG) + 1)

/* ---- "Dark mode" page: its choices (the chosen one gets the mark) and the line under them ---- */
#define CPL_MSG_DARK_NEVER "Never"
#define CPL_MSG_DARK_LIGHTS "With lights on"
#define CPL_MSG_DARK_NIGHT "At night"
#define CPL_MSG_DARK_ALWAYS "Always"
#define CPL_MSG_DARK_CHOSEN " (selected)"
#define CPL_MSG_DARK_BEAM "Lights: "
#define CPL_MSG_DARK_DAY "  Car: "
#define CPL_MSG_DARK_IS_DAY "day"
#define CPL_MSG_DARK_IS_NIGHT "night"
#define CPL_MSG_DARK_UNKNOWN "not known"
#define CPL_MSG_DARK_NEXT "From the next Connect"

/* ---- "Car data" page: its button, and the words of its lines (car_data.h makes the lines: "Engine 92 °C · Oil 104 °C") ---- */
#define CPL_MSG_BTN_CAR "Car data"
#define CPL_MSG_CAR_ENGINE "Engine"
#define CPL_MSG_CAR_OIL "Oil"
#define CPL_MSG_CAR_OUTSIDE "Outside"
#define CPL_MSG_CAR_FUEL "Fuel"
#define CPL_MSG_CAR_RANGE "Range"
#define CPL_MSG_CAR_AVERAGE "Average"
#define CPL_MSG_CAR_GEAR "Gear"
#define CPL_MSG_CAR_MILEAGE "Mileage"

/* ---- The settings menus under Settings (src/plugin/settings_menu.h): their buttons, values and the line under them ---- */
#define CPL_MSG_MENU_BUTTONS "Buttons"
#define CPL_MSG_MENU_DISPLAY "Display"
#define CPL_MSG_MENU_ADVANCED "Advanced"
#define CPL_MSG_MENU_IDRIVE "iDrive keys"
#define CPL_MSG_MENU_WHEEL "Steering wheel"
#define CPL_MSG_MENU_NAVOUT "NAV outside CarPlay"
#define CPL_MSG_MENU_FPS "Frame rate"
#define CPL_MSG_MENU_DRIVE "Driver's side"
#define CPL_MSG_MENU_ABOUT "About"
#define CPL_MSG_MENU_DIAG "Diagnostics"
#define CPL_MSG_MENU_SWITCHES "Workarounds"
#define CPL_MSG_MENU_LOG_LEVEL "Log level"
#define CPL_MSG_LOG_INFO "Info"
#define CPL_MSG_LOG_DEBUG "Debugging"
#define CPL_MSG_MENU_LOG_SIZE "Log size limit"
#define CPL_MSG_MENU_MB_UNIT " MB"
#define CPL_MSG_MENU_RESET "Buttons to defaults"
#define CPL_MSG_MENU_RESET_AGAIN "Press again to reset"
/* the steering wheel's buttons (the iDrive keys are named as on the keys: MENU, OPTION, ...) */
#define CPL_MSG_MENU_VOICE "Voice button"
#define CPL_MSG_MENU_MFL_TEL "Phone button"
#define CPL_MSG_MENU_MFL_SKIP "Skip buttons"
#define CPL_MSG_MENU_WHEEL_TURN "Scroll wheel"
#define CPL_MSG_MENU_WHEEL_PUSH "Wheel push"
#define CPL_MSG_MENU_WHEEL_HOLD "Wheel held"
#define CPL_MSG_MENU_WHEEL_DIR "Wheel direction"
#define CPL_MSG_MENU_CALL_LIST "Phone list"
/* what a key does (cpl_buttons.h actions) */
#define CPL_MSG_ACT_BMW "BMW"   /* stock: the car's own function */
#define CPL_MSG_ACT_NOTHING "Nothing"   /* stock where the car has none (BACK, the wheel held) */
#define CPL_MSG_ACT_HOME "CarPlay Home"
#define CPL_MSG_ACT_BACK "Back"
#define CPL_MSG_ACT_CIC_HOME "CIC menu"
#define CPL_MSG_ACT_MAPS "Maps"
#define CPL_MSG_ACT_NOW_PLAYING "Now Playing"
#define CPL_MSG_ACT_PHONE "Phone"
#define CPL_MSG_ACT_MUSIC "Music"
#define CPL_MSG_ACT_SIRI "Siri"
#define CPL_MSG_ACT_PLAY_PAUSE "Play/Pause"
#define CPL_MSG_ACT_CALL "Calls + Phone"   /* call: answer / end, else CarPlay Phone */
#define CPL_MSG_ACT_CALL_ONLY "Calls + BMW"  /* call_only: answer / end, else the BMW phone */
#define CPL_MSG_ACT_SKIP "Tracks"
#define CPL_MSG_ACT_KNOB "Knob"
#define CPL_MSG_ACT_SELECT "Select"
#define CPL_MSG_MENU_NORMAL "normal"
#define CPL_MSG_MENU_REVERSED "reversed"
#define CPL_MSG_NAV_BMW "BMW navigation"
#define CPL_MSG_NAV_MAPS "CarPlay Maps"
#define CPL_MSG_MENU_CHOSEN " (selected)"
#define CPL_MSG_MENU_FPS_UNIT " fps"
#define CPL_MSG_DRIVE_LHD "Left-hand drive"
#define CPL_MSG_DRIVE_RHD "Right-hand drive"
#define CPL_MSG_DRIVE_LEFT "left"
#define CPL_MSG_DRIVE_RIGHT "right"
#define CPL_MSG_SW_NOSVS "Call audio fix (nosvs)"
#define CPL_MSG_SW_SURVEY "Car data survey"
/* the line under a menu's buttons */
#define CPL_MSG_MENU_NEXT_CONNECT "From the next Connect"
#define CPL_MSG_MENU_NEXT_START "From the next CIC start"
#define CPL_MSG_MENU_NOT_SAVED "Not saved"
#define CPL_MSG_MENU_NEED_EXIT "One key must lead to the CIC menu"
#define CPL_MSG_MENU_RESET_DONE "Buttons reset, from the next Connect"
/* About and Diagnostics: "Version: 2026.12.16", "Picture: on screen" */
#define CPL_MSG_INFO_VERSION "Version"
#define CPL_MSG_INFO_HMIMAIN "HmiMain"
#define CPL_MSG_INFO_CERT "Certificate"
#define CPL_MSG_INFO_NAME "Name on the iPhone"
#define CPL_MSG_INFO_LANG "CIC language"
#define CPL_MSG_INFO_NOT_SUPPORTED "not supported"
#define CPL_MSG_INFO_INSTALLED "installed"
#define CPL_MSG_INFO_MISSING "missing"
#define CPL_MSG_DIAG_CARPLAY "CarPlay"
#define CPL_MSG_DIAG_PICTURE "Picture"
#define CPL_MSG_DIAG_SOUND "Sound"
#define CPL_MSG_DIAG_CALL "Call"
#define CPL_MSG_DIAG_LAST "Last end"
#define CPL_MSG_DIAG_NOT_RUNNING "not running"
#define CPL_MSG_DIAG_READY "ready"
#define CPL_MSG_DIAG_ON_SCREEN "on screen"
#define CPL_MSG_DIAG_CAMERA "camera"
#define CPL_MSG_DIAG_PAUSED "paused"
#define CPL_MSG_DIAG_GIVEN "given back"
#define CPL_MSG_DIAG_NOT_STARTED "not started"
#define CPL_MSG_DIAG_OK "OK"
#define CPL_MSG_DIAG_RETRYING "retrying"
#define CPL_MSG_DIAG_FAILED "failed"
#define CPL_MSG_DIAG_NONE "none"
#define CPL_MSG_DIAG_RINGING "ringing"
#define CPL_MSG_DIAG_ACTIVE "active"

/* ---- Talking to the CIC ---- */
#define CPL_MSG_CIC_NOT_RESPONDING_RETRY "Not responding, try again"
#define CPL_MSG_CIC_NOT_RESPONDING "Not responding"
#define CPL_MSG_CIC_NO_COMMUNICATION "Cannot communicate"
#define CPL_MSG_CIC_THREAD "CIC thread error"
#define CPL_MSG_HMI_THREAD "HMI thread error"
#define CPL_MSG_WRONG_HMI_THREAD "Wrong HMI thread"
#define CPL_MSG_HMIMAIN_DIFFERENT "HmiMain not compatible"
#define CPL_MSG_AUDIO_SERVICE_MISSING "No audio service"
#define CPL_MSG_SERVICE_LAYOUT "Audio service mismatch"
#define CPL_MSG_LISTENER_FAILED "Listener failed"
#define CPL_MSG_ACTION_THREAD "Wrong thread (action)"
#define CPL_MSG_CALLBACK_THREAD "Wrong thread (callback)"
#define CPL_MSG_SOURCE_REFUSED "Video source refused"
#define CPL_MSG_SOURCE_NO_ANSWER "Video source timeout"
#define CPL_MSG_SOURCE_IN_USE "Video source in use, pick another source"
#define CPL_MSG_INPUT_FAILED "Video input failed"
#define CPL_MSG_INPUT_NOT_READY "Video input not ready, try again"
#define CPL_MSG_SOURCE_LATE "Video source late, try again"
#define CPL_MSG_SOURCE_NOT_POSSIBLE "HmiMain not compatible"
#define CPL_MSG_DISC_PLAYING "Disc playing, pick another source"
#define CPL_MSG_CIC_SLOW "CIC slow, try again"
#define CPL_MSG_OPERATION_FAILED "Operation failed"

/* ---- Video helper (cicaalive) and picture ---- */
#define CPL_MSG_LIVE_MISSING "Corrupt Install"
#define CPL_MSG_LIVE_START_FAILED "Video helper failed"
#define CPL_MSG_LIVE_ENDED "Video helper ended"
#define CPL_MSG_LIVE_OTHER "Video in use"
#define CPL_MSG_LAYER_BUSY "Video layer busy"
#define CPL_MSG_PIC_LIB_OLD "Unsupported Install"
#define CPL_MSG_PIC_NO_ROUTE "No picture: no DSP route"
#define CPL_MSG_PIC_NO_LAYERMGR "No picture: no layer manager"
#define CPL_MSG_PIC_SETUP_FAILED "No picture: setup failed"
#define CPL_MSG_PIC_LAYER_REFUSED "No picture: layer refused"
#define CPL_MSG_PIC_TIMEOUT "No picture: timeout"
#define CPL_MSG_PIC_LOST "Picture lost"
#define CPL_MSG_PIC_NONE "No picture"

/* ---- Display steps ---- */
#define CPL_MSG_PLAYER_STARTED "Playing"       /* compared; never shown */
#define CPL_MSG_PLAYER_STOPPED "Stopped"       /* compared */
#define CPL_MSG_PLAYER_ERROR "Stopped (error)" /* compared */
#define CPL_MSG_PLAYER_STOPPING "Stopping..."  /* compared */
#define CPL_MSG_PLAYER_PREPARING "Preparing..."
#define CPL_MSG_PLAYER_AUDIO "Connecting audio..."
#define CPL_MSG_PLAYER_PICTURE "Preparing picture..."
#define CPL_MSG_PLAYER_WAIT "Waiting for CIC..."
#define CPL_MSG_PLAYER_UNKNOWN "Unknown player"
#define CPL_MSG_PLAYER_STILL_CLOSING "Still closing, try again"
#define CPL_MSG_PLAYER_CLOSE_PENDING "Close pending"
#define CPL_MSG_PLAYER_CLOSE_UNCONFIRMED "Close not confirmed, try again"
#define CPL_MSG_PLAYER_CLOSE_REFUSED "Close refused, try again"
#define CPL_MSG_PLAYER_CONFIRM_TIMEOUT "CIC timeout"
#define CPL_MSG_PLAYER_HELPER_ERROR "Player error"
#define CPL_MSG_PLAYER_PREPARE_TIMEOUT "Video timeout"

/* ---- Notes added to the status line (each under 64 characters) ---- */
#define CPL_MSG_NOTE_NO_CAMERA_GUARD "No camera guard"
#define CPL_MSG_NOTE_MIC_REFUSED "Microphone refused"
#define CPL_MSG_NOTE_SOUND_LOST "Sound lost, reopen CarPlay"
#define CPL_MSG_NOTE_DECODER_NO_START "No sound: decoder did not start"
#define CPL_MSG_NOTE_DECODER_FAILED "No sound: decoder failed"

/* ---- iPhone session ---- */
#define CPL_MSG_STATE_WAITING "Waiting for iPhone"
#define CPL_MSG_STATE_CONNECTED "iPhone connected"
#define CPL_MSG_STATE_VERIFIED "iPhone verified"
#define CPL_MSG_STATE_SETTING_UP "Setting up..."
#define CPL_MSG_STATE_RUNNING "CarPlay running"
#define CPL_MSG_STATE_DISCONNECTED "iPhone disconnected"
#define CPL_MSG_USB_RESTARTING "Restarting USB..."
#define CPL_MSG_NO_IPHONE "No iPhone"
#define CPL_MSG_MFI_MISSING "Invalid Certificate" /* MFi identity missing or not matching */
#define CPL_MSG_NO_DSP_ROUTE "No picture: no DSP route"
#define CPL_MSG_AIRPLAY_ERROR "Connection error"
#define CPL_MSG_IAP2_ERROR "Connection error"
#define CPL_MSG_IPHONE_NO_CONNECT "iPhone did not connect"
#define CPL_MSG_SESSION_ENDED "Session ended"
#define CPL_MSG_WL_STARTING "Starting wireless..."
#define CPL_MSG_WL_USB_ERROR "Wireless USB error"
#define CPL_MSG_WL_START_ERROR "Wireless error"
#define CPL_MSG_WL_WAITING "Waiting for iPhone..."
#define CPL_MSG_WL_BT_CONNECTED "Bluetooth connected"
#define CPL_MSG_WL_JOINED "iPhone joined Wi-Fi"
#define CPL_MSG_WL_HAS_ADDRESS "Looking for CarPlay..."
#define CPL_MSG_WL_NOT_STARTED "CarPlay did not start"
#define CPL_MSG_WL_ASKING "Starting CarPlay on iPhone..."

/* ---- Why a session ended (shown when it ends) ---- */
#define CPL_MSG_RESULT_IAP2_ENDED "iPhone disconnected"
#define CPL_MSG_RESULT_MFI_MISSING "Invalid Certificate"
#define CPL_MSG_RESULT_NO_DSP_ROUTE "No DSP route"
#define CPL_MSG_RESULT_AIRPLAY "CarPlay failed to start"
#define CPL_MSG_RESULT_WL_DONGLE "Wi-Fi dongle failed"
#define CPL_MSG_RESULT_WL_BT "Bluetooth USB failed"
#define CPL_MSG_RESULT_WL_FAILED "Wireless failed: %s" /* the step */
#define CPL_MSG_RESULT_NO_IPHONE "No iPhone in CarPlay mode"
#define CPL_MSG_RESULT_IAP2 "CarPlay failed to start"
#define CPL_MSG_RESULT_LEFT_AIRPLAY "iPhone disconnected"
#define CPL_MSG_RESULT_NO_AIRPLAY_WL "iPhone did not connect (Wi-Fi)"
#define CPL_MSG_RESULT_NO_AIRPLAY_USB "iPhone did not connect (USB)"
#define CPL_MSG_RESULT_STOPPED "Stopped"
#define CPL_MSG_RESULT_ENDED "Session ended"

#endif
