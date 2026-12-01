# Architecture et fonctionnement

## Vue d'ensemble

```
┌────────────┐   I²C 400 kHz   ┌─────────────────────┐   USB série 115200   ┌──────────────────────────┐
│  MPU-6050  │ ──────────────▶ │        ESP32         │ ───────────────────▶ │  Navigateur (Chrome/Edge) │
│ accél+gyro │                 │ filtre complémentaire│   "tangage,roulis"   │  Web Serial → Three.js    │
└────────────┘                 └─────────────────────┘      ~50 Hz          └──────────────────────────┘
```

Le travail est réparti en deux :

- **l'ESP32** s'occupe de la physique : lire le capteur et calculer des angles propres ;
- **le navigateur** s'occupe du jeu : il interprète ces angles et affiche la scène 3D.

## 1. Firmware ESP32 (`firmware/capteur_mpu6050`)

### Lecture directe des registres

Pas de bibliothèque : le sketch dialogue avec le MPU-6050 par `Wire`.

1. **Réveil** : le capteur démarre en veille. On écrit `0` dans le registre `0x6B` (PWR_MGMT_1).
2. **Lecture en rafale** : à partir du registre `0x3B` (ACCEL_XOUT_H), on lit 14 octets d'un coup : accéléro X/Y/Z, température (ignorée), gyro X/Y/Z. Chaque valeur tient sur 16 bits signés (octet haut, puis octet bas).

### Calibration du gyroscope

Au repos, un gyroscope ne renvoie jamais exactement 0 : il a un petit décalage. Au démarrage, le sketch fait la moyenne de 300 mesures capteur immobile (`gxOff`, `gyOff`), puis soustrait ce décalage à chaque mesure.

### Angles de l'accéléromètre

Quand le capteur est immobile, l'accéléromètre ne mesure que la gravité. On en déduit l'inclinaison par trigonométrie :

```
roulis  = atan2(ay, az)
tangage = atan2(-ax, √(ay² + az²))
```

C'est juste à long terme, mais bruité : la moindre secousse ajoute une accélération qui fausse le calcul.

### Vitesse du gyroscope

Avec la plage par défaut (±250 °/s), 1 °/s correspond à 131 unités brutes :

```
vitesse (°/s) = (valeur_brute − décalage) / 131
```

En intégrant cette vitesse dans le temps (`angle += vitesse × dt`), on suit les rotations rapides avec précision. Mais la petite erreur s'additionne à chaque mesure : c'est la **dérive**.

### Filtre complémentaire

```
angle = ALPHA × (angle + vitesse_gyro × dt) + (1 − ALPHA) × angle_accéléro      avec ALPHA = 0.96
```

- À court terme, le gyroscope domine : la réponse est rapide et sans bruit.
- À long terme, la petite part d'accéléromètre ramène l'angle vers la vraie valeur : la dérive est corrigée.

`dt` est mesuré avec `micros()` à chaque tour de boucle, donc le filtre reste juste même si la boucle ne tourne pas à vitesse fixe.

### Protocole série

- Débit : 115200 bauds
- Une ligne toutes les 20 ms (≈ 50 Hz), sans `delay()` : la boucle continue de filtrer entre deux envois.
- Format : `tangage,roulis\n` en degrés, deux décimales. Exemple : `-12.40,8.75`
- Les lignes qui commencent par `#` sont des messages d'information (`# Pret !`, `# ERREUR ...`).

Le format texte se lit à l'œil dans le moniteur série, ce qui simplifie le débogage.

## 2. Le jeu web (`web/index.html`)

Une seule page HTML : CSS, HTML et JavaScript (module ES), avec Three.js 0.160 chargé par CDN via une `importmap`.

### Réception Web Serial

1. `navigator.serial.requestPort()` ouvre la fenêtre de choix du port, puis `port.open({ baudRate: 115200 })`.
2. Les signaux DTR/RTS sont relâchés pour que l'ESP32 démarre normalement et ne reste pas bloqué en mode flash.
3. Le flux d'octets passe dans un `TextDecoderStream`, puis il est découpé ligne par ligne sur `\n`.
4. Chaque ligne `tangage,roulis` met à jour `input.rawPitch` et `input.rawRoll`. Un compteur donne la fréquence réelle (Hz) affichée dans le panneau.

Sans capteur, la position de la souris est convertie en angles (±35°) : le jeu reste jouable.

### Traitement des angles

1. **Calibration** : le bouton « Calibrer » enregistre la position actuelle comme zéro (`offP`, `offR`).
2. **Orientation** : échange des axes (capteur monté à 90°) et inversion de chaque axe, au choix.
3. **Lissage** : un filtre passe-bas simple, `lissé += (brut − lissé) × min(1, dt × 12)`, supprime les petits tremblements.
4. **Conversion en position** : l'angle est ramené entre −1 et +1 (`angle / angleMax`, avec `angleMax = 35° / sensibilité`), puis multiplié par les limites de la zone de vol (`XMAX = 14`, `YMAX = 8`). L'avion rejoint cette cible en douceur.
5. **Inclinaison visuelle** : l'avion reprend le tangage et le roulis du capteur (limités à ±60° et ±80°).

### Boucle de jeu

- `requestAnimationFrame`, avec un `dt` plafonné à 50 ms pour éviter les sauts après un onglet en pause.
- **Défilement** : l'avion reste en z = 0 et ce sont les objets qui avancent vers lui. La vitesse augmente jusqu'à 130 unités/s.
- **Rochers** : ils apparaissent à z = −250. 40 % visent la position actuelle de l'avion, pour obliger à bouger. Le rythme d'apparition suit la vitesse.
- **Anneaux** : ils apparaissent toutes les 3 à 6 s. Ils rapportent +50 si l'avion passe à l'intérieur au moment où l'anneau franchit z = 0.
- **Collisions** : test distance/rayon entre l'avion et chaque rocher. Après un choc, 1,5 s d'invulnérabilité (l'avion clignote) et un flash rouge.
- **Caméra** : elle suit l'avion avec un léger retard pour donner une impression de vitesse.
- **Meilleur score** : enregistré dans `localStorage` (protégé par `try/catch`).

### Indicateur d'attitude

Un petit canvas 2D reproduit l'horizon artificiel d'un cockpit : ciel et sol tournés du roulis et décalés du tangage. Il permet de vérifier d'un coup d'œil que le capteur répond dans le bon sens.

## Pistes d'amélioration

- **Reconnexion USB** : fermer proprement le port (`reader.cancel()`, puis `port.close()`) quand le câble est débranché, pour pouvoir se reconnecter sans recharger la page.
- **Filtre passe-bas interne du MPU-6050** : écrire `0x03` dans le registre `0x1A` (DLPF ≈ 44 Hz) pour réduire le bruit de l'accéléromètre à la source.
- **Version sans fil** : envoyer les angles en WebSocket (WiFi) ou en BLE au lieu de l'USB.
- **Mémoire** : libérer le matériau cloné des anneaux traversés.
