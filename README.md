# Pac-Man Clock for Clockwise

**Lot 8** · Classic DOIT ESP32 DEVKIT V1 (4 MB) · 64 × 64 HUB75 RGB matrix.

- [Firmware ZIP and flashing instructions](downloads/Clockwise-Pacman-Lot8-Firmware-ESP32-Interface-Locale.zip)
- [ZIP checksum](downloads/SHA256SUMS.txt)
- [PlatformIO project](clockwise/firmware/) · [Flashing instructions in French](clockwise/LIRE-MOI-LOT8.txt) · [Regression tests](clockwise/tests-pacman/)

## Captures · Screenshots

<img src="docs/images/cadran-lot8.png" alt="Cadran Pac-Man 64 × 64 : quatre fantômes, heure 22 h 55, date 19/12 et année 2026" width="420">

*Cadran 64 × 64 rendu par le code du lot 8, agrandi sans lissage. / 64 × 64 frame rendered by the lot 8 clockface code and scaled without smoothing.*

<img src="docs/images/reglages-sombres-lot8.png" alt="Page locale de l’horloge en mode sombre avec réglages d’affichage et aperçu de l’heure" width="740">

*Page embarquée en mode sombre, capturée dans Chromium avec des valeurs de démonstration. / Embedded dark settings page captured in Chromium with demo values.*

## Français

Cadran Pac-Man pour Clockwise 1.4.3. Ce paquet est cumulatif : il n'est pas nécessaire de flasher les lots précédents.

- Quatre fantômes aux comportements distincts, tunnel latéral, retour des yeux à la cage et animation de capture de Pac-Man.
- Heure centrée, date et année sous la cage. Choix 12/24 h (avec AM/PM) et JJ/MM ou MM/JJ depuis la page de réglages.
- Interface locale avec thèmes Sombre, Clair et Système, sans polices ni styles externes. Le réseau local reste nécessaire. La synchronisation horaire exige un serveur NTP joignable, qui peut être local.

**Vérification :** compilation ESP32, intégrité des binaires et tests du cadran et de la page réussis. Le lot 8 a été flashé et testé sur la matrice HUB75 64 × 64 d’une ESP32 Trinity : l’horloge et l’affichage démarrent, mais le jeu peut boucler après une capture de Pac-Man. Le lot 8 ne permet pas la mise à jour par Wi-Fi. Pour une carte dont le partitionnement est inconnu, lire les instructions avant de flasher.

## English

This cumulative build includes four ghosts with different behaviors, a wraparound tunnel and arcade-style capture animations. It centers the time, displays the date and year, and supports day/month or month/day and 12/24-hour time.
The local settings page offers dark, light and system themes without remote fonts or styles. A local network is still required. Time sync still needs a reachable NTP server, which may be on that network.

The ESP32 build and image checks passed, and the settings page was tested against simulated local responses. Lot 8 was flashed and tested on an ESP32 Trinity with a physical 64 × 64 HUB75 matrix. The clock and display start, but the game can enter a repeated capture loop. Lot 8 does not support Wi-Fi firmware updates.

## Build

Open `clockwise/firmware` in PlatformIO. Target: `esp32dev`; firmware name: `PacmanClock_lot8`.

```powershell
$env:FW_NAME = "PacmanClock_lot8"
pio run -d clockwise/firmware -e esp32dev
```

## Credits

Clockwise by [Jonathas (jnthas)](https://github.com/jnthas/clockwise), based on the [original Pac-Man clockface](https://github.com/jnthas/cw-cf-0x05). The author [agreed to sharing this modified version](https://github.com/jnthas/cw-cf-0x05/issues/11#issuecomment-7874467328). The upstream [Clockwise license](clockwise/LICENSE) and notices are preserved. No new license is asserted for third-party graphics.
