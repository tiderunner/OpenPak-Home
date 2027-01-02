# OpenPak HOME Rettung

Ein eigener Payload für den Fall, dass das HOME-Menü nach einem Firmware-Update nicht mehr startet.
**Design abschalten** verschiebt die Dateien der App aus `atmosphere/contents` in ein neues Backup unter
`switch/OpenPak-Home/backups/`. Die App kann es wieder laden. Danach startet hekate von selbst. Welche Dateien das sind, schreibt die App in
`switch/OpenPak-Home/rescue.txt`. Andere Mods bleiben unberührt.

**Icon-Module aus** hilft, wenn die Konsole beim Start mit „Atmosphere panic“ und der Title ID `00FF69636F6EFF00` (sys-icon)
oder `00FF747765616BFF` (sys-tweak, sys-ticon) abstürzt. Diese Module vertragen sich nicht mit dem Switch Patcher ab 0.8.0.
SOS entfernt nur ihre leere Startmarkierung `flags/boot2.flag`, Module und Icons bleiben auf der SD-Karte. Wieder einschalten
geht mit einem Modul-Manager oder indem du die leere Datei neu anlegst.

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
