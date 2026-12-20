# Pac-Man Clock for Clockwise

**Version Pac-Man 9 · préversion (sources)** · ESP32 Trinity (ESP32 classique, 4 Mo) · matrice HUB75 RGB 64 × 64.

- [Projet PlatformIO](clockwise/firmware/) · [Tests de régression](clockwise/tests-pacman/) · [Documentation de la mise à jour Wi-Fi](clockwise/docs/PACMAN-OTA.md)
- [Ancienne version : lot 8 et son firmware USB](https://github.com/DocGEEK27/pacmanclock/tree/lot-8-interface-locale). Le ZIP du lot 8 ne contient pas la v9.
- Cette branche ne distribue pas de binaire personnalisé ni de paquet OTA. Le code publié ne contient pas de clé de publication.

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

La v9 alterne les points de réapparition de Pac-Man pour éviter que les fantômes rejouent indéfiniment la même capture. Les captures restent possibles.

### Vérification
- **Tests logiciels :** compilation ESP32 et simulations de régression passées. La tenue du correctif sur une longue durée sur la matrice reste à confirmer.
- **Test matériel effectué :** flash USB de la v9 sur ESP32 Trinity, démarrage du cadran sur la matrice 64 × 64 et page de réglages accessible sur le réseau local.
- **Mise à jour Wi-Fi en cours de résolution :** l’essai v9 → v10 a interrompu la connexion et figé l’animation. Après rechargement, la page affichait toujours la v9. La phase exacte de l’échec et le retour arrière automatique ne sont pas confirmés. Ne pas considérer la mise à jour Wi-Fi comme validée.

## English

This cumulative build includes four ghosts with different behaviors, a wraparound tunnel and arcade-style capture animations. It centers the time, displays the date and year, and supports day/month or month/day and 12/24-hour time.
The local settings page offers dark, light and system themes without remote fonts or styles. A local network is still required. Time sync still needs a reachable NTP server, which may be on that network.

Version 9 changes Pac-Man's respawn point to avoid replaying the same capture indefinitely. ESP32 compilation and software regression tests passed. The v9 USB flash, clock startup on a physical ESP32 Trinity / 64 × 64 matrix and local settings page were tested. Long-running gameplay on the matrix still needs validation. The v9 → v10 Wi-Fi attempt stalled; the reloaded page still showed v9. Wi-Fi update troubleshooting is ongoing; on-device rollback has not been validated.

## Build

Open `clockwise/firmware` in PlatformIO. Target: `esp32dev`; firmware name: `PacMan`. The public build disables OTA unless its builder provides their own public verification key.

```powershell
$env:FW_NAME = "PacMan"
pio run -d clockwise/firmware -e esp32dev
```

## Credits

Clockwise by [Jonathas (jnthas)](https://github.com/jnthas/clockwise), based on the [original Pac-Man clockface](https://github.com/jnthas/cw-cf-0x05). The author [agreed to sharing this modified version](https://github.com/jnthas/cw-cf-0x05/issues/11#issuecomment-7874467328). The upstream [Clockwise license](clockwise/LICENSE) and notices are preserved. No new license is asserted for third-party graphics.
