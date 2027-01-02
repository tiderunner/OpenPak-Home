<p align="center">
  <img src="docs/cover.png" alt="OpenPak HOME">
</p>

<p align="center">
  <img src="icon.jpg" width="72" alt="OpenPak HOME">
</p>

<p align="center">
  <a href="https://github.com/tiderunner/openpak-home/releases"><b>Download</b></a> ·
  <a href="RELEASE_NOTES.en.md">Release notes</a> ·
  <a href="README.de.md">Deutsch</a>
</p>

# OpenPak HOME

Homebrew app that builds and installs a Switch 2 style HOME menu directly on the
Switch, with **OpenPak Chat** and **OpenPak eShop** in the HOME menu, plus the **OpenPak Rewards** star (Switch Patcher 0.6.0 or newer).

> Based on [2on1 Installer](https://github.com/natsumecy/2on1-installer) by natsumecy (MIT). **Unofficial fork**, not maintained or supported by natsumecy.
> Free and open source. Not affiliated with natsumecy, OpenPak or Nintendo. Use at your own risk.

## Legal

- **Independent fan project.** Not affiliated with or endorsed by Nintendo or the OpenPak project. Please report questions and bugs [here](https://github.com/tiderunner/openpak-home/issues), not to OpenPak.
- The repo contains no Nintendo system files, keys, games or artwork, and no OpenPak code or artwork. The app reads icons only on your own console.
- No support for piracy. For your own console only, at your own risk. Modified system files can breach Nintendo's terms of use and lead to a ban.
- "Nintendo" and "Switch" are trademarks of Nintendo. "OpenPak" belongs to the OpenPak project.

## The installer

Rendered on a PC, not photos.

<img src="docs/screens/en-start.png" width="420" alt="Start">
<img src="docs/screens/en-main.png" width="420" alt="Main menu">
<img src="docs/screens/en-install.png" width="420" alt="Install choice">
<img src="docs/screens/en-backups.png" width="420" alt="Backups">

## Requirements

- Switch with Atmosphère, firmware **23.0.1, 23.5.0 or 23.6.0** (22.5.0 only with the Switch buttons, the current Switch Patcher no longer supports it)
- For the **OpenPak buttons**: [OpenPak Switch Patcher](https://github.com/openpak/switch-patcher), switched to **OpenPak**. With **Switch buttons** it works without it

## Installation

1. With OpenPak: select **OpenPak** in the OpenPak Switch Patcher.
2. Copy `openpak-home.nro` from the [releases](https://github.com/tiderunner/openpak-home/releases)
   to `sdmc:/switch/OpenPak-Home/`.
3. Start it from the homebrew menu and, the first time, choose **OpenPak buttons** or **Switch buttons**.
4. Choose **Install design** and keep **HOME menu** checked.
5. Reboot.

To remove it, choose **Remove design** in the app and reboot.

## Updates and language

- **Check for update** in the main menu downloads the newest version on the Switch. At start the app asks GitHub for a newer version and shows a dot.
- The **OpenPak icons** switch on the Install screen chooses between OpenPak and stock icons.
- After a firmware update the app warns when OpenPak HOME has to be installed again. If HOME no longer starts at all, use the **OpenPak HOME SOS** rescue menu in hekate (under **More Configs**).
- **Ultrahand is optional** (**Ultrahand menu** switch, off by default): the **OpenPak HOME** package with OpenPak HOME off/on, icons, backup deletion, info and update.
- The app speaks English, German, French, Spanish, Portuguese (Portugal and Brazil), Chinese and Japanese. It follows the console language, or press **−** to choose.
- If it shows **Reinstall needed**, OpenPak has changed since the last install.
- Before an update the app shows what is new.
- Problems: **Y** (About), then **X** saves `sdmc:/switch/OpenPak-Home/report.txt`. Attach that file to your report.

## How it works

- The app builds OpenPak HOME from your console's system files. The system files stay unchanged,
  everything goes to `atmosphere/contents` on the SD card.
- Before each installation it backs up the replaced files to `sdmc:/switch/`. **Manage backups** restores them (**A**), deletes one (**X**) or all (**Y**). With **−** only the newest 5 are kept.
- The OpenPak icons and colours are read from `atmosphere/config/openpak/qlaunch_brand.bin`, i.e. from
  your own OpenPak installation. The repo contains no OpenPak code or artwork files.

## Rescue menu

If hekate is on the SD card, the app creates the boot entry **OpenPak HOME SOS** (under **More Configs**).
If HOME no longer starts, **Disable design** moves the design files into a backup. More in [rescue/](rescue/README.md).

## Good to know

- Make a NAND backup first, ideally use emuMMC.
- Do not mix with NXThemes Installer or other themes.
- **Before opening OpenPak Chat**, save and close your games. OpenPak warns that the console can freeze otherwise.
- **sys-icon, sys-tweak and sys-ticon** do not work with Switch Patcher 0.8.0 or newer, the console can crash at boot. Move `00FF69636F6EFF00` or `00FF747765616BFF` out of `atmosphere/contents` first. The app warns you. If it already happened: **OpenPak HOME SOS → Icon modules off** (sys-icon / sys-tweak off) in hekate.
- If the Switch Patcher is set to **Stock Nintendo Icons**, there are no OpenPak icons. Press **X** there and choose others.
- The OpenPak notification (overlay) is not adapted.
- Switching back to Nintendo? Install OpenPak HOME again, otherwise the OpenPak icons stay.
- **HOME does not start?** Use **OpenPak HOME SOS** in hekate, or delete `atmosphere/contents/0100000000001000` on the SD card.

## Credits and license

- **2on1 UI and 2on1 Installer (the base of this fork):** [natsumecy](https://github.com/natsumecy), MIT license (see [LICENSE](LICENSE))
- The French texts are based on the translation by [natsumecy](https://github.com/natsumecy) (2on1 Installer 0.3.4).
- **OpenPak:** [OpenPak project](https://github.com/openpak). Name and logo belong to the project.
- The original thanks 761699368 (tekqart) and haydn213 for testing.
- Libraries: FreeType (Portions of this software are copyright © 2026 The FreeType Project,
  [license](source/third_party/freetype/FTL.TXT)), texture2ddecoder (MIT),
  stb_truetype (public domain), [Zstandard](source/third_party/zstd/LICENSE) (BSD), Pillow resampling (HPND)
