<p align="center">
  <img src="docs/cover.png" alt="OpenPak HOME">
</p>

<p align="center">
  <img src="icon.jpg" width="72" alt="OpenPak HOME">
</p>

<p align="center">
  <a href="https://github.com/tiderunner/openpak-home/releases"><b>Download</b></a> ·
  <a href="RELEASE_NOTES.md">Patchnotes</a> ·
  <a href="README.md">English</a>
</p>

# OpenPak HOME

Homebrew-App, die ein HOME-Menü im Switch-2-Look direkt auf der Switch baut und
installiert, mit **OpenPak Chat** und **OpenPak eShop** im HOME-Menü, dazu dem Stern für **OpenPak Rewards** (Switch Patcher ab 0.6.0).

> Basiert auf [2on1 Installer](https://github.com/natsumecy/2on1-installer) von natsumecy (MIT). **Inoffizieller Fork**, von natsumecy weder betreut noch unterstützt.
> Kostenlos und quelloffen. Nicht verbunden mit natsumecy, OpenPak oder Nintendo. Nutzung auf eigene Gefahr.

## Rechtliches

- **Unabhängiges Fan-Projekt.** Nicht verbunden mit oder unterstützt von Nintendo oder dem OpenPak-Projekt. Bei Fragen und Fehlern melde dich [hier](https://github.com/tiderunner/openpak-home/issues), nicht bei OpenPak.
- Im Repo liegen keine Systemdateien, Schlüssel, Spiele oder Grafiken von Nintendo und weder Code noch Grafiken von OpenPak. Symbole liest die App erst auf deiner Konsole.
- Keine Unterstützung für Raubkopien. Nur für deine eigene Konsole, auf eigene Gefahr. Veränderte Systemdateien können gegen die Nutzungsbedingungen von Nintendo verstoßen und zu einer Sperre führen.
- „Nintendo“ und „Switch“ sind Marken von Nintendo. „OpenPak“ gehört dem OpenPak-Projekt.

## Der Installer

Am PC gerendert, keine Fotos.

<img src="docs/screens/de-start.png" width="420" alt="Start">
<img src="docs/screens/de-main.png" width="420" alt="Hauptmenü">
<img src="docs/screens/de-install.png" width="420" alt="Auswahl">
<img src="docs/screens/de-backups.png" width="420" alt="Backups">

## Voraussetzungen

- Switch mit Atmosphère, Firmware **23.0.1, 23.5.0 oder 23.6.0** (22.5.0 nur mit Switch-Buttons, der aktuelle Switch Patcher unterstützt sie nicht mehr)
- Für die **OpenPak-Buttons**: [OpenPak Switch Patcher](https://github.com/openpak/switch-patcher), auf **OpenPak** umgeschaltet. Mit **Switch-Buttons** geht es auch ohne

## Installation

1. Mit OpenPak: im OpenPak Switch Patcher **OpenPak** auswählen.
2. `openpak-home.nro` aus den [Releases](https://github.com/tiderunner/openpak-home/releases)
   nach `sdmc:/switch/OpenPak-Home/` kopieren.
3. Im Homebrew-Menü starten und beim ersten Mal **OpenPak-Buttons** oder **Switch-Buttons** wählen.
4. **Design installieren** wählen und **HOME-Menü** angehakt lassen.
5. Neu starten.

Zum Entfernen in der App **Design entfernen** wählen und neu starten.

## Updates und Sprache

- **Nach Update suchen** im Hauptmenü lädt die neueste Version direkt auf der Switch. Beim Start fragt die App GitHub nach einer neuen Version und zeigt dann einen Punkt an.
- Der Schalter **OpenPak-Icons** unter „Installieren“ wählt zwischen OpenPak- und Original-Icons.
- Nach einem Firmware-Update warnt die App, wenn OpenPak HOME neu installiert werden muss. Startet das HOME-Menü gar nicht mehr, hilft das Rettungsmenü **OpenPak HOME SOS** in hekate (unter **More Configs**).
- **Ultrahand ist optional** (Schalter **Ultrahand-Menü**, standardmäßig aus): Paket **OpenPak HOME** mit OpenPak HOME aus/an, Icons, Backups löschen, Info und Update.
- Die App gibt es auf Deutsch, Englisch, Französisch, Spanisch, Portugiesisch (Portugal und Brasilien),
  Chinesisch und Japanisch. Sie folgt der Sprache der Konsole, mit **−** wählst du selbst.
- Zeigt sie **Neu installieren**, hat sich OpenPak seit der letzten Installation geändert.
- Vor einem Update zeigt die App, was neu ist.
- Bei Problemen: **Y** (Info), dann **X** speichert `sdmc:/switch/OpenPak-Home/report.txt`. Häng die Datei an deine Meldung an.

## So funktioniert es

- Die App baut OpenPak HOME aus den Systemdateien deiner Konsole. Die Systemdateien selbst bleiben
  unverändert, alles landet auf der SD-Karte in `atmosphere/contents`.
- Vor jeder Installation legt sie ein Backup der ersetzten Dateien in `sdmc:/switch/OpenPak-Home/` an. Unter **Backups verwalten** lädst du sie (**A**), löschst eines (**X**) oder alle (**Y**). Mit **−** behält sie nur die neuesten 5.
- Die OpenPak-Symbole liest sie aus `atmosphere/config/openpak/qlaunch_brand.bin`, also aus deiner
  eigenen OpenPak-Installation, samt der Farben. Im Repo liegen weder Code noch Grafikdateien von OpenPak.

## Rettungsmenü

Ist hekate auf der SD-Karte, legt die App den Boot-Eintrag **OpenPak HOME SOS** an (unter **More Configs**).
Startet HOME nicht mehr, verschiebt **Design abschalten** die Design-Dateien in ein Backup. Mehr unter [rescue/](rescue/README.de.md).

## Gut zu wissen

- Vorher ein NAND-Backup machen, am besten im emuMMC nutzen.
- Nicht mit NXThemes Installer oder anderen Themes mischen.
- **Vor dem Öffnen von OpenPak Chat** Spiele speichern und schließen. Laut OpenPak kann die Konsole sonst einfrieren.
- **sys-icon, sys-tweak und sys-ticon** vertragen sich nicht mit dem Switch Patcher ab 0.8.0, die Konsole kann beim Start abstürzen. Vorher `00FF69636F6EFF00` oder `00FF747765616BFF` aus `atmosphere/contents` verschieben. Die App warnt davor. Ist es schon passiert: in hekate **OpenPak HOME SOS → Icon-Module aus**.
- Steht der Switch Patcher auf **Stock Nintendo Icons**, gibt es keine OpenPak-Icons. Dort **X** drücken und andere wählen.
- Die OpenPak-Benachrichtigung (Overlay) ist nicht angepasst.
- Zurück auf Nintendo? OpenPak HOME neu installieren, sonst bleiben die OpenPak-Symbole.
- **HOME startet nicht?** In hekate **OpenPak HOME SOS** nutzen, oder auf der SD-Karte den Ordner `atmosphere/contents/0100000000001000` löschen.

## Credits und Lizenz

- **2on1 UI und 2on1 Installer (Grundlage dieses Forks):** [natsumecy](https://github.com/natsumecy), MIT-Lizenz (siehe [LICENSE](LICENSE))
- Die französischen Texte beruhen auf der Übersetzung von [natsumecy](https://github.com/natsumecy) (2on1 Installer 0.3.4).
- **OpenPak:** [OpenPak-Projekt](https://github.com/openpak). Name und Logo gehören dem Projekt.
- Dank des Originals an 761699368 (tekqart) und haydn213 fürs Testen.
- Bibliotheken: FreeType (Portions of this software are copyright © 2026 The FreeType Project,
  [Lizenz](source/third_party/freetype/FTL.TXT)), texture2ddecoder (MIT),
  stb_truetype (public domain), [Zstandard](source/third_party/zstd/LICENSE) (BSD), Pillow-Resampling (HPND)
