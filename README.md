# 🟡 Pac-Man Clockface – Custom Version with 4 Ghosts  
### For Clockwise (ESP32 + RGB HUB75 LED Matrix)

This project is a customized version of the *Pac-Man* clockface for the **Clockwise** LED matrix clock.  
It adds **four animated ghosts** that follow Pac-Man in real time, while keeping all original behaviors intact:

- Pac-Man pathfinding using **BFS**
- Food and super-food logic
- Smooth animation (mouth open/close)
- Invincibility mode
- Full time and date display

The result: a living, retro, arcade-inspired animated clock.

---

## 🎨 Visual Overview

<img src="docs/images/cadran-v15-4-fantomes.png" alt="Pac-Man v15 : Blinky rouge, Pinky rose, Inky cyan et Clyde orange" width="420">

*V15 clockface render / Rendu du cadran v15.*

Four ghosts move through the maze, mimicking the iconic arcade style:

- 👻 **Red (Blinky)**
- 🌸 **Pink/Magenta (Pinky)**
- 💎 **Cyan (Inky)**
- 🟠 **Orange (Clyde)**

Each ghost is rendered as a 5×5 pixel sprite integrated directly into the Clockwise rendering engine.

---

## ⚙️ Improved Settings

- The settings page is served by the clock on the local network. It uses no external fonts or styles, so the page works without internet access as long as your device can reach the clock.
- Choose **Dark**, **Light**, or **System**. The browser remembers the theme without changing the LED display.
- Set the time to **12 or 24 hours** and the date to **DD/MM or MM/DD** independently of the time zone. The page separates settings that require a restart from those that take effect immediately.

[Dark mode preview](https://github.com/DocGEEK27/pacmanclock/blob/v15-trinity/docs/images/reglages-sombres-lot8.png)

---

## 📂 Project Structure




# 🟡 Pac-Man Clockface – Version Personnalisée avec 4 Fantômes  
### Pour Clockwise (ESP32 + Matrice RGB HUB75)

Ce projet est une version améliorée du clockface *Pac-Man* pour l’horloge connectée **Clockwise**.  
Il ajoute **quatre fantômes animés** qui suivent Pac-Man en temps réel, tout en laissant intactes les fonctionnalités originales :

- Déplacements intelligents de Pac-Man via **BFS**
- Gestion de la nourriture et super nourriture
- Animation fluide (bouche ouverte/fermée)
- Effet d’invincibilité
- Affichage complet de l’heure et de la date

Le résultat : une horloge vivante, rétro, et hypnotisante.

---

## 🎨 Aperçu Visuel

Quatre fantômes parcourent le labyrinthe dans le style du jeu d’arcade :

- 👻 **Rouge (Blinky)**
- 🌸 **Rose (Pinky)**
- 💎 **Cyan (Inky)**
- 🟠 **Orange (Clyde)**

Chaque fantôme est un sprite pixel-art 5×5 intégré au moteur d'affichage Clockwise.

---

## ⚙️ Paramétrage amélioré

- La page est hébergée par l’horloge et accessible sur le réseau local. Elle n’utilise ni polices ni styles externes : pas besoin d’Internet tant que ton appareil peut joindre l’horloge.
- Choisis le thème **Sombre**, **Clair** ou **Système**. Le navigateur mémorise ton choix sans modifier l’affichage de la matrice.
- Règle l’heure en **12 ou 24 h** et la date en **JJ/MM ou MM/JJ**, indépendamment du fuseau horaire. La page distingue les réglages immédiats de ceux qui nécessitent un redémarrage.

<img src="https://raw.githubusercontent.com/DocGEEK27/pacmanclock/0a8b3716c4150e476dc3a367083dfdacd3069ecd/docs/images/reglages-sombres-lot8.png" alt="Page locale de réglages de l’horloge en mode sombre" width="740">

*Aperçu de la page en mode sombre, avec des valeurs de démonstration.*

---

## 📂 Structure du projet

