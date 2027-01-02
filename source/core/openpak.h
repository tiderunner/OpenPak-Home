#pragma once
#include "buf.h"

// The buttons that differ between the two looks, for the start screen: Online/Chat, eShop and
// GameShare/Rewards. Read on the console from the system's own HOME menu and from the user's OpenPak
// install, so the app carries no icon of either.
enum { BTN_ONLINE, BTN_SHOP, BTN_SHARE, BTN_COUNT };
typedef struct {
    bool ok, colour;                 // colour: rgb is used, else tint
    uint8_t tint[3], disc[3];        // disc: the round button's own colour, when has_disc
    bool has_disc;
    uint8_t a[40 * 40], rgb[3][40 * 40];
} ButtonIcon;

bool openpak_button_icons(const uint8_t *brand, size_t brand_n, ButtonIcon out[BTN_COUNT]);
bool stock_button_icons(const uint8_t *szs, size_t szs_n, ButtonIcon out[BTN_COUNT]);    // the stock ResidentMenu.szs

// OpenPak icons on the 2on1 HOME menu.
//
// OpenPak replaces the eShop and Online buttons in memory, but leaves ResidentMenu.szs alone once a
// file on the SD card overrides it, which 2on1 does. So the installer draws the icons of the user's
// own OpenPak install into the ResidentMenu.szs it builds. No OpenPak code or artwork is in this
// repository: everything is read from OPENPAK_BRAND on the console at install time.
#define OPENPAK_BRAND "atmosphere/config/openpak/qlaunch_brand.bin"
#define OPENPAK_SETTINGS "atmosphere/config/openpak/home_settings.ini"
#define OPENPAK_HOME  "0100000000001000/romfs/lyt/ResidentMenu.szs"

// Replaces *szs (a built ResidentMenu.szs) with a copy that shows the OpenPak icons. Returns false
// and leaves *szs as it is when brand or szs is not what is expected.
// Since Switch Patcher 0.8.0 the HOME bar icons can be set to the stock ones, which removes
// OPENPAK_BRAND although OpenPak is on. path: OPENPAK_SETTINGS on the SD card.
bool openpak_set_to_stock(const char *path);

// A module that puts its own icons on HOME and starts with the console, when OpenPak is that of
// Switch Patcher 0.8.0 or newer: both take over the system service ns:am2, and the module crashes
// at boot. Returns its name and sets *tid (its folder in atmosphere/contents), or NULL.
const char *openpak_icon_clash(const char *root, const char **tid);

bool openpak_brand_home(const uint8_t *brand, size_t brand_n, uint8_t **szs, size_t *szs_n);
