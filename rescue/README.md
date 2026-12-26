# OpenPak HOME rescue

A payload of its own for the case that the HOME menu no longer starts after a firmware update.
**Disable design** moves the app's files from `atmosphere/contents` into a new backup under
`switch/OpenPak-Home/backups/`. The app can load it again. hekate then starts by itself. The app lists these files in
`switch/OpenPak-Home/rescue.txt`. Other mods are left alone.

![Menu](../docs/rescue.png)

## Testing

On start the app puts everything in place itself (if there is a `bootloader` folder):

- `bootloader/payloads/openpak-home-rescue.bin`
- `bootloader/ini/openpak-home.ini` (boot entry)
- `bootloader/res/openpak_home_nobox.bmp` (icon)

Then in hekate: **Launch → More Configs → OpenPak HOME SOS**.

Controls: select with volume, confirm with power (no touch).
The console powers off after three minutes without input. "Back to hekate" starts `bootloader/update.bin`.

## Licence

The payload is built with the source of [hekate](https://github.com/CTCaer/hekate) (v6.5.6, naehrwert and CTCaer)
and is under the GPL-2.0 like it (see [LICENSE](LICENSE)). The app itself stays under MIT.
