# OpenPak HOME Rettung

Ein eigener Payload für den Fall, dass das HOME-Menü nach einem Firmware-Update nicht mehr startet.
**Design abschalten** verschiebt die Dateien der App aus `atmosphere/contents` in ein neues Backup unter
`switch/OpenPak-Home/backups/`. Die App kann es wieder laden. Danach startet hekate von selbst. Welche Dateien das sind, schreibt die App in
`switch/OpenPak-Home/rescue.txt`. Andere Mods bleiben unberührt.

![Menü](../docs/rescue.png)

## Testen

Die App legt beim Start alles selbst an (wenn es den Ordner `bootloader` gibt):

- `bootloader/payloads/openpak-home-rescue.bin`
- `bootloader/ini/openpak-home.ini` (Boot-Eintrag)
- `bootloader/res/openpak_home_nobox.bmp` (Symbol)

In hekate dann **Launch → More Configs → OpenPak HOME SOS**.

Bedienung: mit Lautstärke wählen, mit Power bestätigen (kein Touch).
Nach drei Minuten ohne Eingabe schaltet sich die Konsole aus. „Zurück zu hekate“ startet `bootloader/update.bin`.

## Lizenz

Der Payload wird mit dem Quellcode von [hekate](https://github.com/CTCaer/hekate) (v6.5.6, naehrwert und CTCaer)
gebaut und steht wie dieser unter der GPL-2.0 (siehe [LICENSE](LICENSE)). Die App selbst bleibt unter MIT.
