# Composants et câblage

## Liste des composants

| Composant | Quantité | Remarque |
|-----------|----------|----------|
| ESP32 Dev Module (WROOM-32) | 1 | Toute carte ESP32 avec port USB-série convient |
| Module GY-521 (MPU-6050) | 1 | Accéléromètre + gyroscope, bus I²C |
| Câbles Dupont femelle-femelle | 4 | |
| Câble USB (données, pas seulement charge) | 1 | |

## Câblage ESP32

| GY-521 | ESP32 |
|--------|-------|
| VCC | 3V3 |
| GND | GND |
| SCL | GPIO 22 |
| SDA | GPIO 21 |
| AD0 | non branché (ou GND) → adresse I²C `0x68` |
| INT, XDA, XCL | non utilisés |

> Le GY-521 a son propre régulateur : il accepte 3,3 V ou 5 V sur VCC. Sur ESP32, 3V3 suffit.

## Câblage Arduino Uno / Nano (variante)

Le même sketch fonctionne sans modification.

| GY-521 | Arduino |
|--------|---------|
| VCC | 5V |
| GND | GND |
| SCL | A5 |
| SDA | A4 |

## Adresse I²C

- `0x68` : AD0 à la masse ou non branché (par défaut)
- `0x69` : AD0 relié à VCC. Il faut alors modifier `const uint8_t MPU = 0x69;` dans le sketch.

## Orientation du capteur

Le jeu propose une case **« Échanger les axes »** (cochée par défaut) pour un capteur monté tourné de 90°. Si l'avion monte quand tu penches à droite, coche ou décoche cette case. Utilise ensuite **Inverser tangage** ou **Inverser roulis** si un sens est inversé.

## Dépannage

| Symptôme | Cause probable |
|----------|----------------|
| `# ERREUR : capteur MPU-6050 introuvable` | SDA et SCL inversés, mauvaise adresse, fil mal enfoncé |
| Le bouton « Connecter » ne liste aucun port | Câble USB de charge uniquement, ou pilote CP210x / CH340 absent |
| Le port est « déjà utilisé » | Le moniteur série de l'Arduino IDE est encore ouvert |
| Fréquence à 0 Hz | L'ESP32 est resté en mode flash : appuie sur EN (reset) |
| L'avion dérive lentement | Le capteur a bougé pendant la calibration : reset l'ESP32 capteur à plat, puis « Calibrer » |
