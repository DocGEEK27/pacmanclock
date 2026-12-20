# Mise à jour Pac-Man sur Trinity (expérimentale)

La Trinity du lot 8 a deux partitions applicatives de 0x140000 octets, plus
otadata. Le firmware lot 8 mesurait 999 248 octets. L'installation initiale
du firmware qui implémente OTA nécessite encore l'USB. Ne pas redistribuer
un build avec des clés de test ou avant les essais sur la carte.

## Mode local et canal en ligne

Le paquet `.cwota` contient une image d'application, pas un ZIP de flash
complet. La signature couvre la cible, la version croissante, la longueur et
le SHA-256 de l'image. Le firmware vérifie la signature avec mbedTLS avant
d'écrire et n'active la partition qu'après le contrôle de l'image intégrale.
Une déconnexion n'active pas l'image partielle. Aucun flash de bootloader,
des partitions ou des préférences par Wi-Fi. Le bouton local fonctionne
sans Internet, sur le réseau de l'horloge.

Le compilateur fixe `CW_RELEASE_NUMBER` à une valeur entière croissante.
Le fichier `firmware/lib/cw-commons/PacManReleaseKey.h` peut contenir
`static constexpr char CW_OTA_PUBLIC_KEY[]` avec la clé **publique** P-256.
L’assistant `tools/Clef-PacMan-hors-ligne.html` permet de créer la paire,
télécharger la clé privée chiffrée et signer les prochains binaires dans
Edge ou Chrome, hors ligne et sans shell. Partager uniquement le PEM
public. Garder une sauvegarde de la clé privée chiffrée et de son mot de
passe : perdre cette clé empêcherait de signer les mises à jour suivantes
pour un firmware déjà installé avec ce public PEM.

Sans clé, pas de formulaire ni de flash réseau. Ne jamais copier la clé
privée dans le dépôt, le paquet, un journal ou un binaire.

Pour rendre l'automatique disponible, `PacManUpdateChannel.h` fournit
`CW_OTA_RELEASE_URL` (HTTPS, réponse 200 directe avec Content-Length, sans
redirection) et `CW_OTA_ROOT_CA` (certificat CA PEM). Une URL GitHub de
téléchargement qui redirige ne remplit pas ce contrat telle quelle. Sans
canal ni CA, le mode automatique ne contacte rien. Une fois le canal
configuré, l'utilisateur doit cocher l'option ; l'état par défaut est
désactivé. L'application vérifie les mises à jour signées au plus une fois
par journée de fonctionnement, après connexion. Il n'y a pas de serveur de
publication activé dans cette copie.

## Vérification de démarrage et essai matériel

Le SDK ESP32 Arduino 2.0.17 active le retour arrière dans son bootloader.
Le firmware retarde la validation automatique d'Arduino, et ne confirme
l'image qu'après démarrage de la matrice, activité du cadran et réseau
connecté. Une image en essai non validée n'est pas considérée installée.
Le premier flash USB n'est pas une OTA et ne constitue pas un essai du
retour arrière. Il faut une installation A connue bonne et B dans l'autre
partition.

Avant de livrer : relever versions et réglages après USB ; tester une
mise à jour B signée ; refuser paquet corrompu, mauvaise cible/clé, ancienne
version et coupure pendant le transfert ; vérifier que le processus reste
sur A dans ces cas. Puis tester une B qui ne valide pas sa santé, vérifier
le retour à A et les réglages. Essayer à la fois réseau local sans Internet
et le canal prévu, en gardant l'automatique désactivé sur le premier boot.

### État sur Trinity
Le 20 décembre 2026, la v15 a été testée après flash USB sur la Trinity.
Le suivi de progression figure dans le code, mais l’installation Wi-Fi
et le retour arrière automatique ne sont pas validés sur le matériel.
L’essai v9 → v10 avait échoué et la page rechargée affichait toujours v9.
En v15, fermer la page locale de réglages après usage supprime les pauses
du jeu dues à ses actualisations périodiques ; ce n’est pas un correctif firmware.
