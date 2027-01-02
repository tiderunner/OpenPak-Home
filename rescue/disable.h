// What the rescue menu can switch off: the design, and the modules that show own icons.
#pragma once

typedef enum {
	OFF_DONE,    // all of it is off
	OFF_NOTHING, // there was nothing to switch off
	OFF_FAILED,  // something could not be switched off
} off_result_t;

// Moves the app's files into a normal backup. now: "YYYYMMDD-HHMMSS". The SD card must be mounted.
off_result_t design_off(const char *now);

// Stops sys-icon, sys-tweak and sys-ticon from starting with the console. They use the same system
// service as OpenPak from Switch Patcher 0.8.0 on and crash at boot. Only the empty boot2.flag goes,
// as in the usual module managers; the modules and the icons stay. The SD card must be mounted.
off_result_t icon_modules_off(void);
