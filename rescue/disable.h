// Switching the design off: move the app's files into a normal backup.
#pragma once

typedef enum {
	OFF_DONE,    // every file was moved
	OFF_NOTHING, // no list from the app, or none of its files is there
	OFF_FAILED,  // something could not be moved
} off_result_t;

// now: "YYYYMMDD-HHMMSS". The SD card must be mounted.
off_result_t design_off(const char *now);
