# Pac-Man Clock v15 for Clockwise · 4 fantômes / 4 ghosts

**Version Pac-Man 15 (sources)** · ESP32 Trinity (4 Mo) · matrice HUB75 64 × 64.

[Projet PlatformIO](clockwise/firmware/) · [Tests de régression](clockwise/tests-pacman/) · [Mise à jour Wi-Fi (expérimentale)](clockwise/docs/PACMAN-OTA.md)

Cette branche contient le code source, sans binaire personnalisé ni clé de publication. Les [versions précédentes](https://github.com/DocGEEK27/pacmanclock/branches) restent séparées.

## Captures · Screenshots

<img src="docs/images/cadran-v15-4-fantomes.png" alt="Cadran Pac-Man v15 : Blinky rouge, Pinky rose, Inky cyan et Clyde orange" width="420">

*Rendu du cadran v15 avec les quatre fantômes, agrandi sans lissage. / V15 clockface render with all four ghosts, scaled without smoothing.*

<img src="docs/images/reglages-sombres-lot8.png" alt="Page locale de l’horloge en mode sombre avec réglages d’affichage et aperçu de l’heure" width="740">

*Page embarquée en mode sombre, capturée dans Chromium avec des valeurs de démonstration. / Embedded dark settings page captured in Chromium with demo values.*

## Français

Cadran Pac-Man pour Clockwise 1.4.3 : quatre fantômes, tunnel latéral, animations de capture et retour des yeux à la cage. Heure centrée, date et année, formats 12/24 h et JJ/MM ou MM/JJ, page locale avec thèmes clair, sombre et système.

- **Après une capture**, Pac-Man réapparaît ailleurs dans la même manche. Les pastilles déjà mangées restent absentes et les autres restent visibles.
- **Après la dernière pastille**, un bref flash annonce une nouvelle manche, avec toutes les pastilles.

### Vérification

- **Sur la Trinity :** flash USB, affichage et corrections de jeu vérifiés par le propriétaire sur sa matrice.
- **Sur ordinateur :** compilation ESP32, tests ciblés et huit heures de jeu simulé (1 285 captures, 421 fins de manche).
- **Limite connue :** laisser la page de réglages ouverte peut provoquer de brèves pauses toutes les 2 à 3 secondes. Fermer la page après réglage supprime les pauses, sans reflasher. La v15 ne corrige pas ce défaut.
- **Wi-Fi :** la progression est intégrée, mais l'installation sans fil et le retour arrière automatique ne sont pas validés sur Trinity.

## English

Version 15 preserves the current maze and its remaining pellets after Pac-Man is caught. Pac-Man respawns in a different location. Only completing the maze starts a new round, with a brief flash.

USB flashing and the gameplay fixes were checked on a physical Trinity. ESP32 compilation and eight hours of simulation passed (1,285 captures and 421 completed rounds). Leaving the settings page open can briefly pause the animation every 2–3 seconds; close it when done. On-device Wi-Fi installation and rollback have not been validated.

### Improved Settings

- The settings page is served by the clock on the local network. It uses no external fonts or styles, so the page works without internet access as long as your device can reach the clock.
- Choose **Dark**, **Light**, or **System**. The browser remembers the theme without changing the LED display.
- Set the time to **12 or 24 hours** and the date to **DD/MM or MM/DD** independently of the time zone. The page separates settings that require a restart from those that take effect immediately.

[Dark mode preview](docs/images/reglages-sombres-lot8.png)

## Build

Open `clockwise/firmware` in PlatformIO. Target: `esp32dev`; firmware name: `PacMan`. The public build disables OTA unless its builder provides their own public verification key.

```powershell
$env:FW_NAME = "PacMan"
pio run -d clockwise/firmware -e esp32dev
```

## Credits

Clockwise by [Jonathas (jnthas)](https://github.com/jnthas/clockwise), based on the [original Pac-Man clockface](https://github.com/jnthas/cw-cf-0x05). The author [agreed to sharing this modified version](https://github.com/jnthas/cw-cf-0x05/issues/11#issuecomment-7874467328). The upstream [Clockwise license](clockwise/LICENSE) and notices are preserved. No new license is asserted for third-party graphics.
