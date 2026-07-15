# TuxFoot — v0.10.3

Jeu de football 3D avec Tux, la mascotte Linux. Écrit en **C++ / Qt 6 / Qt Quick 3D**, jouable au clavier (1 ou 2 joueurs) avec une IA. Licence **MIT** (voir [`LICENSE`](LICENSE)).

Socle du projet : une fenêtre Qt Quick 3D qui affiche un terrain de football vu « télé ». **M1** ajoute un joueur Tux déplaçable au clavier, une boucle de jeu à pas fixe et le pont C++↔QML. **M2** ajoute le ballon (physique : gravité, frottement, rebonds), le dribble et la frappe, deux cages, la détection de but et le score. **M3** ajoute deux équipes de 11 (dont gardien), en formation 4-4-2, l'IA (poursuite, dribble, passe, tir, formation) et la sélection automatique du joueur contrôlé. **M4** ajoute un second joueur au clavier, les modes 1 joueur / coop / versus, et une caméra adaptative. **M5** ajoute la boucle de jeu complète : menu d'accueil, machine à états (coup d'envoi, jeu, pause, mi-temps, fin de match), chrono, transitions et sons. **M6** ajoute la finition : niveaux de difficulté IA (Facile / Normal / Difficile), marquages du terrain, stade et filets, et une animation de course procédurale du Tux.

> **Modèle 3D du Tux** : les joueurs sont pour l'instant construits en primitives (aucun asset binaire requis, le projet compile toujours). Pour brancher un vrai modèle glTF animé, voir **`INTEGRATION_GLTF.md`**.

## Déroulé d'une partie

Au lancement, le **menu d'accueil** s'affiche : choisis le mode avec `1` / `2` / `3` (ou la souris), puis `Entrée` pour lancer le match. Deux mi-temps de 2 minutes s'enchaînent, avec coup d'envoi, mi-temps et écran de fin ; `Entrée` revient au menu depuis l'écran de résultats.

## Commandes

- **Menu** : `1` / `2` / `3` choisir le mode · `4` / `5` / `6` difficulté · `Entrée` jouer · `Échap` quitter
- **Joueur 1** (flèche jaune) : déplacement `Z Q S D`, sprint `Maj`, tir `Espace`
- **Joueur 2** (flèche cyan) : déplacement **flèches**, sprint `Ctrl`, tir `Entrée`
- **En match** : `P` pause · `Échap` retour au menu

## Sons (optionnels)

Le jeu cherche des fichiers dans un dossier `sounds/` placé **à côté de l'exécutable** : `sifflet.wav`, `frappe.wav`, `but.wav`, `ovation.wav` (cri de joie sur but) et `foule.wav` (ambiance de foule en boucle pendant le match). S'ils sont absents, le jeu fonctionne en silence. Dépose tes propres WAV pour activer le son.

## Langues

La langue de l'interface suit automatiquement celle du système (détectée via `QLocale`), avec repli sur l'**anglais** si elle n'est pas prise en charge. 16 langues européennes sont incluses (en, fr, de, es, it, pt, nl, pl, sv, da, no, fi, cs, ro, el, hu) ; en ajouter une = un bloc dans `src/i18n/Localization.cpp`.

## Arborescence

```
tuxfoot/
├── CMakeLists.txt            # build : exécutable, sources C++, module QML
├── src/
│   ├── main.cpp              # point d'entrée : monde + pont + boucle, charge Main
│   ├── model/
│   │   ├── Entity.h          # base : position, vitesse, orientation
│   │   ├── Player.h          # joueur : équipe, rôle, formation, attributs
│   │   └── Ball.h            # ballon : rayon, restitution
│   ├── input/
│   │   └── InputManager.*    # état clavier → intention de déplacement
│   ├── core/
│   │   ├── Action.h          # action décidée (déplacement + frappe)
│   │   ├── GameWorld.*       # état du monde, équipes, physique, règles
│   │   └── GameLoop.*        # boucle à pas fixe 60 Hz (QTimer + accumulateur)
│   ├── ai/
│   │   └── AIController.*    # IA : poursuite, dribble, passe, tir, formation
│   ├── audio/
│   │   └── SoundManager.*    # sons (sifflet/frappe/but), optionnels
│   └── bridge/
│       ├── SceneBridge.*     # QObject "game" : ballon, score, phase, clavier, sons
│       └── PlayerListModel.* # liste des joueurs exposée au Repeater3D
└── qml/
    ├── Main.qml              # fenêtre + routage clavier selon la phase
    ├── MainMenu.qml          # menu d'accueil (choix du mode)
    ├── Hud.qml               # score, chrono, messages de transition
    ├── PitchView3D.qml       # scène 3D : terrain, marquages, stade, cages, ballon, joueurs
    ├── PlayerNode.qml        # un Tux (primitives) animé, couleur d'équipe + repère
    ├── PitchMarkings.qml     # lignes, rond central, surfaces, points de penalty
    ├── StadiumNode.qml       # tribunes et panneaux publicitaires
    └── GoalNode.qml          # une cage (poteaux, barre, filets)
```

## Comment le C++ et le QML communiquent

Dans `main.cpp`, un `SceneBridge` (un `QObject`) est exposé à QML via `setContextProperty("game", &bridge)`. Côté QML, `PitchView3D` affiche les joueurs avec un `Repeater3D` sur le modèle `game.players` (un `PlayerListModel`) et lie le ballon à `game.ballX/Y/Z` ; `Main.qml` renvoie chaque touche au moteur avec `game.setKey(...)`. La `GameLoop` fait avancer la simulation par pas fixes de 1/60 s puis appelle `bridge.sync()`, qui rafraîchit le modèle et émet le signal réévaluant les liaisons QML. Résultat : le rendu suit fidèlement l'état calculé en C++.

## Comment les fichiers s'enchaînent

`main.cpp` crée un `QQmlApplicationEngine` et charge `Main.qml` par son chemin de ressource : `engine.load(QUrl("qrc:/qt/qml/TuxFoot/qml/Main.qml"))`. On n'utilise **pas** `loadFromModule` car cette fonction n'existe qu'à partir de **Qt 6.5**, alors que le projet vise Qt ≥ 6.4 (Ubuntu 24.04 / Linux Mint 22.x). Fonctionnement :

- Dans `CMakeLists.txt`, `qt_add_qml_module(tuxfoot URI TuxFoot ...)` déclare un **module QML** nommé `TuxFoot`. Tous les fichiers listés dans `QML_FILES` sont **compilés et embarqués dans le binaire** (plus besoin de fichier `.qrc` écrit à la main comme en Qt 5).
- Le `RESOURCE_PREFIX "/qt/qml"` est fixé explicitement pour que le chemin `qrc:` soit identique sur Qt 6.4 et 6.5+ (la politique `QTP0001` de 6.5 le mettrait sinon à `/qt/qml`, mais 6.4 utiliserait `/`).
- Chaque fichier `.qml` dont le nom commence par une majuscule reste un **type** réutilisable dans le module. À l'intérieur, `Main.qml` peut utiliser `PitchView3D { }` directement, sans `import`, puisque les deux vivent dans le même module.

C'est la raison pour laquelle il ne faut **pas** renommer les fichiers en minuscule ni les déplacer sans mettre à jour `QML_FILES`.

## Prérequis sous Arch Linux

```bash
# Qt 6 + Quick 3D + outils de build
sudo pacman -S --needed qt6-base qt6-declarative qt6-quick3d cmake ninja qt6-tools

# Pilote Vulkan (backend par défaut de Qt 6). Selon ta carte :
sudo pacman -S vulkan-icd-loader vulkan-radeon      # AMD
# ou
sudo pacman -S vulkan-icd-loader nvidia-utils        # NVIDIA
# ou
sudo pacman -S vulkan-icd-loader vulkan-intel        # Intel
```

`qt6-tools` fournit Qt Creator via le paquet `qtcreator` (`sudo pacman -S qtcreator`).

## Prérequis sous Ubuntu / Linux Mint

Cible vérifiée : **Linux Mint 22.x** (base **Ubuntu 24.04 LTS**, Qt **6.4.2**). Tout est dans le dépôt *universe* (activé par défaut sur Mint) :

```bash
sudo apt update
sudo apt install build-essential cmake ninja-build \
  qt6-base-dev qt6-base-dev-tools qt6-declarative-dev \
  qt6-quick3d-dev qt6-shadertools-dev qt6-multimedia-dev qtcreator
```

Point de vigilance : Qt Creator (`qtcreator`) **n'installe pas** les paquets de développement Qt6. Il faut ajouter explicitement `qt6-quick3d-dev` (Qt Quick 3D), `qt6-shadertools-dev` (indispensable : Quick 3D en dépend pour compiler les shaders) et `qt6-declarative-dev` (Qt Quick/QML), sinon `find_package(Qt6 … Quick3D)` échoue à la configuration CMake. Le projet exige Qt ≥ 6.4, ce qui correspond au Qt 6.4.2 de cette version.

### Dépannage : carte graphique ancienne (erreurs de shaders)

Si le lancement affiche en boucle « `No GLSL shader code found (versions tried: 120)` » et « `Failed to build graphics pipeline state` », le GPU/pilote ne fournit que **OpenGL 2.1** alors que Qt Quick 3D exige **OpenGL 3.3+**. Force le rendu logiciel (Mesa llvmpipe) :

```bash
LIBGL_ALWAYS_SOFTWARE=1 tuxfoot
```

C'est fonctionnel mais lent ; sur un GPU récent, l'accélération matérielle est utilisée automatiquement.

### Dépannage : `i18n`/`keys` valent `null` en QML

Symptôme : « `TypeError: Cannot call method 't' of null` » ou « `Cannot read property 'revision' of null` ». C'est le signe qu'on lance un **ancien binaire installé** (`tuxfoot` depuis le PATH) au lieu de celui qu'on vient de recompiler. Lance `./build/tuxfoot`, ou réinstalle le paquet à jour.

### Dépannage : bibliothèque manquante au lancement

Si le binaire lancé depuis le dossier de build affiche une erreur du type « `libQt6Concurrent.so.6` : cannot open shared object file », c'est une bibliothèque runtime de Qt Quick 3D non installée. Installe le paquet correspondant :

```bash
sudo apt install libqt6concurrent6t64
```

En lançant depuis le dossier de build, aucune résolution de dépendances n'a lieu ; installer le paquet **`.deb`** (via `apt`) tire automatiquement toutes ces bibliothèques.

## Ouvrir et lancer dans Qt Creator

1. **Ouvrir le projet** : `Fichier > Ouvrir un fichier ou un projet…` puis sélectionne le **`CMakeLists.txt`** à la racine. Qt Creator reconnaît un projet CMake, pas un dossier — c'est ce fichier qui fait foi.

2. **Choisir le kit** : au premier chargement, Qt Creator propose l'écran *Configure Project*. Coche le kit basé sur **Qt 6.x** (celui qui pointe vers `/usr` sur Arch). Décoche les kits Qt 5 ou « Desktop » sans Qt s'ils apparaissent. Clique **Configure Project** : Qt Creator lance alors `cmake` et crée un dossier de build (ex. `build/Desktop-Debug/`).

3. **Construire** : bouton marteau en bas à gauche, ou `Ctrl+B`. La première configuration télécharge/résout les dépendances Qt via `find_package`.

4. **Lancer** : bouton triangle vert, ou `Ctrl+R`. Une fenêtre 1280×720 s'ouvre sur le terrain vert avec le ballon. `Échap` ferme l'application.

## Points spécifiques à Qt Creator

- **Mode Projects (Ctrl+5)** : c'est là qu'on gère la configuration CMake (Debug/Release), le dossier de build, et les variables passées à CMake. Si tu ajoutes un fichier `.cpp` ou `.qml`, mets-le dans `CMakeLists.txt` puis **relance CMake** (menu `Build > Run CMake`, ou automatique à la sauvegarde du `CMakeLists.txt`).

- **Ajouter des fichiers** : Qt Creator peut proposer d'ajouter un nouveau fichier au `CMakeLists.txt`, mais avec les modules QML c'est parfois manuel — vérifie toujours que tout nouveau `.qml` figure bien dans `QML_FILES`, sinon il ne sera pas embarqué et tu auras une erreur « type non trouvé » au lancement.

- **Édition QML** : l'éditeur de code fonctionne parfaitement. Le *Qt Quick Designer* (éditeur visuel) est optionnel et peut être désactivé (`Aide > À propos des plugins`) si tu préfères éditer le QML à la main — recommandé pour un projet piloté par le code.

- **Aperçu live** : sur un fichier QML ouvert, `Outils > QML/JS > … Preview` (ou l'icône œil) permet de recharger la scène sans relancer tout le build. Pratique pour régler la caméra ou les matériaux.

- **Débogage** : les `console.log()` en QML et les points d'arrêt C++ apparaissent dans le panneau *Application Output* (`Alt+3`). Utile dès qu'on branchera la logique C++ au jalon M1.

## Vérifier le backend de rendu

Pour confirmer que Vulkan est bien utilisé, lance depuis un terminal avec la trace RHI :

```bash
QSG_INFO=1 ./build/Desktop-Debug/tuxfoot
```

La sortie indique le backend choisi (`Using QRhi ... with Vulkan`). En cas de souci de pilote Vulkan, force le repli OpenGL sans recompiler :

```bash
QSG_RHI_BACKEND=opengl ./build/Desktop-Debug/tuxfoot
```

## Licence

TuxFoot est distribué sous licence **MIT** — voir le fichier [`LICENSE`](LICENSE).

```
Copyright (c) 2026 Patrick Fox (LIBRE EXPERT)
```

En résumé : tu peux utiliser, copier, modifier, distribuer et vendre le logiciel, y compris à des fins commerciales, à condition de conserver la notice de copyright et de licence. Le logiciel est fourni « tel quel », sans garantie.

Tux, la mascotte de Linux, est l'œuvre de Larry Ewing ; pense à créditer l'auteur original si tu diffuses des assets dérivés du modèle officiel.

## Auteur

Patrick Fox — **LIBRE EXPERT**, Clermont-Ferrand.
