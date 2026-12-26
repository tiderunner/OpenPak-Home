// The rescue payload and its hekate boot entry ("More Configs").
#pragma once
#include <stdbool.h>
#include <stdint.h>

// Put payload, icon and boot entry from <rom> onto the card at <root>, if hekate is there.
// Only files that differ are written. Nothing else in bootloader/ is touched.
void rescue_install(const char *root, const char *rom);

// Write <root>/switch/OpenPak-Home/rescue.txt: the files the payload moves away. Paths already
// listed stay, so files of an older install are not forgotten. system may be "".
void rescue_list(const char *root, char (*managed)[160], uint32_t n, const char *system);
