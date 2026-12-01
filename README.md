# ESP32 MPU-6050 Avion 3D

Pilote un avion 3D dans ton navigateur simplement en inclinant un capteur MPU-6050. Il te faut un ESP32 et un câble USB, rien d'autre.

C'est un petit projet pour étudier le capteur de mouvement GY-521 (MPU-6050). L'ESP32 calcule l'inclinaison du capteur (tangage et roulis) et l'envoie environ 50 fois par seconde en USB. Une page web la récupère avec **Web Serial** et la transforme en pilotage d'un avion en **Three.js** : il faut éviter les rochers et traverser les anneaux dorés.

![Démo](assets/demo.gif)
*(GIF de démo à venir)*

## Fonctionnalités

- ✈️ **Pilotage par inclinaison** : penché à gauche ou à droite, l'avion vire ; penché vers l'avant ou l'arrière, il descend ou il monte
- 🧮 **Filtre complémentaire** sur l'ESP32 : il combine le gyroscope (réactif) et l'accéléromètre (stable) pour donner des angles fluides et sans dérive
- 📦 **Aucune bibliothèque Arduino à installer** : le capteur est lu directement par ses registres I²C
- 🔌 **Web Serial** : la page lit le port USB directement, sans serveur ni application
- 🛩️ **Scène 3D Three.js** : avion construit en primitives, rochers, anneaux bonus, nuages, caméra de poursuite, vitesse progressive
- 🎛️ **Panneau capteur** : indicateur d'attitude, fréquence reçue (Hz), calibration du zéro, sensibilité, échange et inversion des axes
- 🖱️ **Mode souris** quand le capteur n'est pas branché
- 🏆 Score, 3 vies et meilleur score sauvegardé dans le navigateur

## Matériel

| Composant | Rôle |
|-----------|------|
| ESP32 (Dev Module) | Lecture du capteur, calcul des angles, envoi série USB |
| Module GY-521 (MPU-6050) | Accéléromètre 3 axes + gyroscope 3 axes (I²C) |
| Câble USB | Alimentation + liaison série avec le PC |

Détails du câblage : [hardware/composants.md](hardware/composants.md)

## Installation

### 1. Arduino IDE

1. Installe l'Arduino IDE (2.x recommandé).
2. Ajoute le support des cartes ESP32 via le Gestionnaire de cartes (`https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json` dans les URLs de gestionnaire de cartes supplémentaires).
3. Sélectionne ta carte : **ESP32 Dev Module**.

### 2. Bibliothèques

Aucune à installer : `Wire` est inclus avec le core ESP32.

### 3. Flasher le firmware

1. Ouvre `firmware/capteur_mpu6050/capteur_mpu6050.ino`.
2. Branche l'ESP32 en USB, sélectionne le bon port et téléverse.
3. Ouvre le moniteur série à **115200 bauds** : tu dois voir `# Capteur detecte`, puis `# Pret !`, puis des lignes du type `-12.40,8.75`.
4. **Ferme le moniteur série** avant de lancer le jeu : un port série ne peut être ouvert que par un seul programme à la fois.

### 4. Lancer le jeu

Web Serial ne marche que dans **Chrome ou Edge** (ordinateur), et sur une page servie en `https://` ou `localhost`.

- **En ligne** : active GitHub Pages sur ce dépôt et ouvre `https://khadimethiam.github.io/esp32-mpu6050-avion-3d/web/`.
- **En local** : depuis le dossier du projet, lance `python -m http.server 8000` puis ouvre `http://localhost:8000/web/`.

Ensuite :

1. Clique sur **Connecter le capteur (USB)** et choisis le port de l'ESP32.
2. Pose le capteur à plat et ne le bouge pas pendant la calibration (environ 1 seconde).
3. Clique sur **Jouer** (ou appuie sur Espace) et incline le capteur.

> Three.js est chargé depuis un CDN : il faut une connexion internet au premier lancement.

## Comment ça marche

**1. Deux capteurs, deux défauts.** Le MPU-6050 contient un accéléromètre et un gyroscope. L'accéléromètre sent la gravité : il sait où est le « bas », mais il est bruité et réagit à chaque secousse. Le gyroscope mesure la vitesse de rotation : il est très réactif, mais son angle calculé dérive avec le temps.

**2. Le filtre complémentaire.** À chaque mesure, l'ESP32 garde 96 % de l'angle prédit par le gyroscope et 4 % de l'angle donné par l'accéléromètre :

```
angle = 0.96 × (angle + vitesse_gyro × dt) + 0.04 × angle_accéléro
```

On obtient la réactivité du gyroscope, et l'accéléromètre corrige doucement la dérive.

**3. Un protocole série minimal.** L'ESP32 envoie une ligne texte toutes les 20 ms : `tangage,roulis`. Les lignes qui commencent par `#` sont des messages d'information, affichés dans le journal du panneau.

**4. Côté navigateur.** Web Serial lit le flux USB ligne par ligne. Les angles sont recentrés (calibration), lissés pour supprimer les tremblements, puis convertis en position et en inclinaison de l'avion dans la scène 3D.

Plus de détails techniques : [docs/architecture.md](docs/architecture.md)

## Structure du projet

```
esp32-mpu6050-avion-3d/
├── firmware/     # Sketch Arduino (.ino) qui tourne sur l'ESP32
├── web/          # Le jeu : une seule page HTML (Three.js + Web Serial)
├── hardware/     # Liste des composants et câblage
├── docs/         # Architecture et fonctionnement détaillé
└── assets/       # GIF de démo, captures d'écran
```

## À propos

Projet réalisé par **Bamba IoT** : développement web et IoT au Sénégal.

- 🌐 Site : [bambaiot.com](https://bambaiot.com)
- 💼 LinkedIn : khadimemthiam
- 📸 Instagram : [@bamba.iot](https://instagram.com/bamba.iot)
- ▶️ YouTube : [@bamba-iot](https://youtube.com/@bamba-iot)
- 🐙 GitHub : [khadimethiam](https://github.com/khadimethiam)

## Licence

Ce projet est sous licence MIT : voir [LICENSE](LICENSE).
