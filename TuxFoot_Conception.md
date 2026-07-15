# TuxFoot — Document de conception technique

**Jeu de football 3D avec Tux, la mascotte Linux**
Version 1.0 — 14 juillet 2026 — Patrick Fox / LIBRE EXPERT

---

## 1. Vision et objectifs

TuxFoot est un jeu de simulation de football en 3D dans lequel les joueurs sont incarnés par **Tux**, la mascotte Linux (et ses déclinaisons colorées pour distinguer les équipes). Le jeu se veut nerveux et accessible : on joue à la manette de touches (clavier), en un ou deux joueurs sur le même écran, avec une IA pour les coéquipiers et l'équipe adverse.

Objectifs de conception :

- **Jouabilité immédiate** : match rapide, prise en main en quelques secondes.
- **3D moderne mais légère** : rendu propre (ombres, éclairage, matériaux PBR simples) tournant confortablement sur une machine de bureau standard sous Arch Linux / KDE 6.
- **Code maintenable en C++** : logique de jeu en C++, interface et scène 3D en QML/Qt Quick 3D, séparation nette entre moteur et présentation.
- **Extensible** : on doit pouvoir ajouter des équipes, des stades, des règles (tacles, hors-jeu) sans réécrire le cœur.

Périmètre du **v1 jouable** : un match 5 contre 5 (dont 1 gardien), terrain unique, deux buts, chronomètre, score, hors-jeu désactivé, tacles simples, mode 1 ou 2 joueurs.

---

## 2. Contraintes et environnement cible

| Élément | Choix |
|---|---|
| OS de développement | Arch Linux, KDE Plasma 6 |
| Langage | C++17 (logique) + QML (vue) |
| Framework | **Qt 6** (6.5 LTS ou plus récent) |
| Rendu 3D | **Qt Quick 3D** (RHI → Vulkan par défaut) |
| IDE | Qt Creator |
| Build | **CMake** (recommandé avec Qt 6) |
| Entrées | Clavier (2 mappings simultanés) |
| Audio | Qt Multimedia (`QSoundEffect`) |

> **Note sur le backend graphique** : Qt 6 ne dépend plus d'une API 3D fixe mais passe par le **RHI** (Rendering Hardware Interface), qui choisit un backend (Vulkan, OpenGL, Metal…). Sous Linux, Qt 6 sélectionne **Vulkan** par défaut — le backend le plus récent et le plus performant. On laisse donc ce choix par défaut sans rien forcer. Le code de rendu (Qt Quick 3D) est identique quel que soit le backend ; on pourra, si besoin de compatibilité sur une machine ancienne, retomber sur OpenGL via `QSG_RHI_BACKEND=opengl` — mais ce n'est pas la cible.

---

## 3. Choix d'architecture : pourquoi Qt Quick 3D

Qt propose deux voies pour la 3D :

1. **OpenGL pur via `QOpenGLWidget`** : contrôle total, mais tout est à écrire (chargement de meshes, shaders GLSL, gestion caméra/lumières, scene graph). Long et coûteux.
2. **Qt Quick 3D** (retenu) : moteur de scène déclaratif au-dessus du RHI (Vulkan par défaut sous Linux). On décrit la scène en QML (`View3D`, `Model`, `DirectionalLight`, `PerspectiveCamera`, `PrincipledMaterial`), on importe des modèles `.mesh`/glTF, on obtient ombres et PBR « gratuitement ». Le C++ pilote la logique et pousse les positions/rotations vers QML.

**Conséquence architecturale : le modèle MVC.**

- **Modèle / moteur (C++)** : état du match, physique, IA, boucle de jeu. Aucune dépendance à l'UI.
- **Vue (QML + Qt Quick 3D)** : affiche la scène 3D et l'interface (menus, HUD). Purement passive.
- **Pont (C++ → QML)** : des objets `QObject` exposés au moteur QML via `qmlRegisterType` / propriétés `Q_PROPERTY` + signaux. La vue s'abonne aux changements de position et rend.

Ce découplage permet de tester le moteur sans fenêtre, et de remplacer la vue (ex. rendu 2D de debug) sans toucher au gameplay.

---

## 4. Structure du projet

```
tuxfoot/
├── CMakeLists.txt
├── src/
│   ├── main.cpp                  # bootstrap Qt, force OpenGL, charge main.qml
│   ├── core/
│   │   ├── GameLoop.{h,cpp}      # boucle à pas fixe (fixed timestep)
│   │   ├── Match.{h,cpp}         # état global d'un match
│   │   ├── GameStateMachine.{h,cpp}
│   │   └── Config.{h,cpp}        # réglages, mapping touches
│   ├── model/
│   │   ├── Entity.{h,cpp}        # base : position, vitesse, orientation
│   │   ├── Player.{h,cpp}        # joueur (Tux)
│   │   ├── Ball.{h,cpp}
│   │   ├── Team.{h,cpp}
│   │   └── Field.{h,cpp}         # dimensions terrain, buts, lignes
│   ├── physics/
│   │   ├── PhysicsWorld.{h,cpp}  # intégration, collisions
│   │   └── Collision.{h,cpp}
│   ├── ai/
│   │   ├── AIController.{h,cpp}  # machine à états par joueur IA
│   │   ├── Behaviors.{h,cpp}     # poursuite, passe, tir, marquage
│   │   └── Tactics.{h,cpp}       # formation, rôles
│   ├── input/
│   │   ├── InputManager.{h,cpp}  # clavier → intentions joueur
│   │   └── PlayerController.{h,cpp}
│   └── bridge/
│       ├── SceneBridge.{h,cpp}   # QObject exposé à QML (positions)
│       └── MatchViewModel.{h,cpp}# score, chrono, état pour le HUD
├── qml/
│   ├── main.qml                  # fenêtre + StackView (menu ↔ match)
│   ├── MainMenu.qml
│   ├── OptionsMenu.qml
│   ├── PitchView3D.qml           # View3D : terrain, joueurs, ballon, caméra
│   ├── PlayerNode.qml            # un Tux instancié
│   ├── Hud.qml                   # score, chrono
│   └── PauseMenu.qml
├── assets/
│   ├── models/                   # tux.mesh/gltf, ball, goal, stadium
│   ├── textures/                 # pelouse, peau Tux, pub bords
│   └── sounds/                   # sifflet, foule, coup de pied
└── tests/
    └── test_physics.cpp          # tests unitaires du moteur (Qt Test)
```

---

## 5. Boucle de jeu (game loop)

Le cœur temporel utilise un **pas fixe** (fixed timestep) pour une physique déterministe et reproductible, avec interpolation du rendu. La logique tourne à 60 Hz ; le rendu suit le rafraîchissement de l'écran via le `frameSwapped` de Qt Quick.

Principe : on accumule le temps écoulé et on avance la simulation par tranches fixes `dt = 1/60 s`. Ce qui reste (`accumulator`) sert à interpoler les positions à l'affichage pour éviter le tremblement.

```cpp
// GameLoop.cpp (extrait)
void GameLoop::tick(double frameTimeSec) {
    accumulator_ += std::min(frameTimeSec, 0.25); // borne anti-spirale
    while (accumulator_ >= kFixedDt) {
        match_->fixedUpdate(kFixedDt);   // input, IA, physique
        accumulator_ -= kFixedDt;
    }
    const double alpha = accumulator_ / kFixedDt;
    match_->interpolate(alpha);          // positions lissées pour le rendu
    bridge_->syncToQml();                // pousse vers Qt Quick 3D
}
```

Ordre d'un `fixedUpdate` :

1. **Entrées** : `InputManager` transforme l'état clavier en intentions (direction, tir, passe) pour les joueurs humains.
2. **IA** : chaque `AIController` décide de son action.
3. **Résolution des actions** : déplacements, tirs, passes appliquent des forces/impulsions.
4. **Physique** : intégration des vitesses, collisions joueur↔ballon, ballon↔terrain/buts, joueur↔joueur.
5. **Règles** : détection de but, sortie de balle, remise en jeu, fin de mi-temps.

Le déclencheur de `tick()` : un `QTimer` à haute fréquence **ou**, plus propre, le signal `QQuickWindow::beforeRendering` / `frameSwapped` qui cadence naturellement sur la vsync.

---

## 6. Modèle de données et entités

Hiérarchie simple, orientée composition légère :

- **`Entity`** : `QVector3D position`, `QVector3D velocity`, `float yaw` (orientation), `float radius` (collision cylindrique). Méthodes `integrate(dt)`.
- **`Ball : Entity`** : masse, coefficient de frottement (roulement + air), rebond. Le ballon a en plus une composante verticale (le terrain est un plan `y = 0`, gravité sur `y`).
- **`Player : Entity`** : appartient à une `Team`, possède un `role` (gardien, défenseur, milieu, attaquant), des attributs (vitesse max, accélération, puissance de frappe), un état `controlledBy` (HUMAN_1, HUMAN_2, AI), et un flag « possède le ballon ».
- **`Team`** : couleur (skin Tux), liste de joueurs, sens d'attaque (+X ou −X), formation.
- **`Field`** : longueur/largeur, position des deux buts, lignes (touche, surface), utilisé par la physique et l'IA.
- **`Match`** : deux `Team`, un `Ball`, le score, le chrono, l'état (`GameStateMachine`), et l'orchestration du `fixedUpdate`.

Coordonnées : repère main droite, terrain dans le plan **XZ**, altitude sur **Y**. Terrain centré à l'origine ; but équipe A à `x = -L/2`, but équipe B à `x = +L/2`.

---

## 7. Rendu 3D (Qt Quick 3D)

La scène est décrite en QML. Le C++ ne fait que mettre à jour des propriétés de position/rotation exposées via le `SceneBridge`.

Éléments de scène :

- **Terrain** : un `Model` plan texturé (pelouse), matériau `PrincipledMaterial` mat. Lignes du terrain soit texturées, soit en géométrie fine.
- **Buts** : modèles cages (poteaux + filet transparent).
- **Joueurs** : un `Repeater3D` instancie N `PlayerNode.qml`, chacun étant un modèle Tux coloré par équipe. La position/rotation vient d'un modèle de données exposé par le C++.
- **Ballon** : sphère texturée (motif classique noir/blanc), avec rotation liée à sa vitesse.
- **Caméra** : `PerspectiveCamera` en vue « télé » (légèrement en hauteur, suit le barycentre de l'action). Mode 2 joueurs : caméra fixe large ou dézoom dynamique pour garder tout le monde visible.
- **Éclairage** : une `DirectionalLight` avec ombres portées (`castsShadow: true`) + lumière d'ambiance. Un `SceneEnvironment` gère le fond (ciel/stade) et l'antialiasing (`SSAA`/`MSAA`).

Squelette QML :

```qml
// PitchView3D.qml (extrait)
View3D {
    anchors.fill: parent
    environment: SceneEnvironment {
        clearColor: "#87b7e0"
        backgroundMode: SceneEnvironment.Color
        antialiasingMode: SceneEnvironment.MSAA
        antialiasingQuality: SceneEnvironment.High
    }

    PerspectiveCamera {
        id: cam
        position: sceneBridge.cameraPos      // piloté par le C++
        eulerRotation: sceneBridge.cameraRot
        fieldOfView: 55
    }

    DirectionalLight {
        eulerRotation.x: -50
        castsShadow: true
        shadowMapQuality: Light.ShadowMapQualityHigh
    }

    Model {                                   // terrain
        source: "#Rectangle"
        scale: Qt.vector3d(pitch.lengthM/100, 1, pitch.widthM/100)
        eulerRotation.x: -90
        materials: PrincipledMaterial {
            baseColorMap: Texture { source: "qrc:/assets/textures/grass.png" }
            roughness: 0.9
        }
    }

    Repeater3D {                              // joueurs Tux
        model: sceneBridge.players            // liste exposée depuis C++
        delegate: PlayerNode {
            position: model.pos
            eulerRotation.y: model.yaw
            teamColor: model.color
        }
    }

    Model {                                   // ballon
        source: "qrc:/assets/models/ball.mesh"
        position: sceneBridge.ballPos
        eulerRotation: sceneBridge.ballSpin
    }
}
```

Pont C++ → QML : `SceneBridge` est un `QObject` avec des `Q_PROPERTY` (`ballPos`, `cameraPos`, un `QAbstractListModel players`) et le signal `changed` émis à chaque `syncToQml()`. On l'enregistre via `engine.rootContext()->setContextProperty("sceneBridge", &bridge)`.

---

## 8. Physique

Physique **maison, simplifiée** (pas de moteur externe type Bullet, inutile pour du foot arcade) :

- **Intégration** : semi-implicite d'Euler (`v += a·dt; p += v·dt`), stable et suffisant.
- **Ballon** : gravité sur Y, frottement de roulement au sol, léger frottement de l'air, rebond avec coefficient de restitution quand `y ≤ 0`. Effet (spin) optionnel en v2.
- **Collisions joueur ↔ ballon** : cylindres/sphères. Si un joueur touche le ballon sans action, il le pousse doucement ; avec action de frappe, on applique une impulsion dans la direction visée.
- **Collisions joueur ↔ joueur** : répulsion douce pour éviter la superposition (les joueurs ne se traversent pas).
- **Bords et buts** : le ballon rebondit sur les poteaux ; franchissement de la ligne de but → événement `GOAL`. Sortie en touche → remise en jeu.

Extrait d'intégration du ballon :

```cpp
void Ball::integrate(double dt) {
    velocity.setY(velocity.y() - kGravity * dt);      // gravité
    QVector3D horiz(velocity.x(), 0, velocity.z());
    horiz *= std::pow(kGroundFriction, dt);           // frottement sol
    velocity.setX(horiz.x()); velocity.setZ(horiz.z());
    position += velocity * dt;
    if (position.y() <= radius) {                      // rebond sol
        position.setY(radius);
        velocity.setY(-velocity.y() * kRestitution);
    }
}
```

La détection de but et de sortie est faite après l'intégration, dans `Match::checkRules()`.

---

## 9. Contrôles clavier (1 et 2 joueurs)

Qt Quick capte le clavier via `Keys` / `Item.focus`. On centralise dans un `InputManager` C++ qui maintient l'état des touches (enfoncée/relâchée) et le convertit en **intentions** par joueur, indépendantes du framerate.

Chaque joueur humain contrôle **le joueur le plus proche du ballon de son équipe** (sélection automatique, comme dans les jeux de foot arcade), avec bascule automatique quand la situation change.

Mapping par défaut (configurable dans `OptionsMenu`) :

| Action | Joueur 1 | Joueur 2 |
|---|---|---|
| Haut / Bas / Gauche / Droite | Z / S / Q / D | Flèches |
| Tir / Frappe | Espace | Entrée (pavé) |
| Passe | A (ou Maj gauche) | Ctrl droit |
| Sprint | E | Maj droite |
| Tacle | W | 0 (pavé) |

Le mouvement est **directionnel absolu** (la direction pressée = direction sur le terrain, orientée selon la caméra), ce qui est le plus intuitif au clavier. La puissance de frappe est proportionnelle à la durée d'appui sur la touche de tir (jauge).

```cpp
// InputManager : conversion touches -> intention
PlayerIntent InputManager::intentFor(int humanSlot) const {
    PlayerIntent it;
    const auto& m = mappings_[humanSlot];
    QVector3D dir;
    if (isDown(m.up))    dir.setZ(-1);
    if (isDown(m.down))  dir.setZ(+1);
    if (isDown(m.left))  dir.setX(-1);
    if (isDown(m.right)) dir.setX(+1);
    it.moveDir = dir.normalized();
    it.sprint  = isDown(m.sprint);
    it.shoot   = isDown(m.shoot);          // durée -> puissance
    it.pass    = pressed(m.pass);
    it.tackle  = pressed(m.tackle);
    return it;
}
```

En 2 joueurs, les deux peuvent être dans la **même équipe** (coopératif contre l'IA) ou en **équipes opposées** (versus) — choix dans le menu.

---

## 10. Intelligence artificielle

L'IA est structurée en deux niveaux : **individuel** (machine à états par joueur) et **collectif** (tactique d'équipe).

### 10.1 Niveau individuel — machine à états

Chaque joueur IA possède un `AIController` avec une FSM (finite state machine) :

- **IDLE / POSITION** : rejoindre sa position de formation (calculée à partir du rôle et de la position du ballon).
- **CHASE** : le joueur désigné « chasseur » poursuit le ballon (interception : viser le point d'interception futur, pas la position actuelle).
- **DRIBBLE** : possède le ballon, avance vers le but adverse en évitant les adversaires.
- **PASS** : cherche le coéquipier le mieux placé (ligne de passe dégagée, plus avancé) et frappe vers lui.
- **SHOOT** : dans la zone de tir avec angle correct → frappe cadrée.
- **MARK** : marquer un adversaire (défenseurs) ou couvrir un espace.
- **GOALKEEP** : le gardien reste sur sa ligne, sort au bon moment, se place sur la trajectoire.

Transitions pilotées par des conditions : distance au ballon, possession, zone du terrain, pression adverse.

```cpp
void AIController::update(double dt) {
    switch (state_) {
    case State::Chase:
        if (hasBall())            transitionTo(decideOffensive());
        else if (!isChaser())     transitionTo(State::Position);
        else steerToward(interceptPoint(ball_));
        break;
    case State::Dribble:
        if (canShoot())           transitionTo(State::Shoot);
        else if (underPressure()) transitionTo(State::Pass);
        else dribbleToward(opponentGoal());
        break;
    // ... Pass, Shoot, Mark, Position, Goalkeep
    }
}
```

### 10.2 Niveau collectif — tactique

- **Formation** : positions relatives (ex. 1-2-1-1 pour du 5v5) exprimées en fractions du terrain. Le point d'ancrage de la formation se décale selon la position du ballon (bloc qui monte/descend).
- **Rôles dynamiques** : un seul « chasseur » par équipe (le plus proche du ballon) ; les autres tiennent leur poste ou se démarquent.
- **Niveaux de difficulté** : on module vitesse de réaction (délai de décision), précision des passes/tirs (bruit ajouté à la direction), et agressivité (distance de pressing). Facile / Normal / Difficile.

### 10.3 Techniques utilisées

- **Steering behaviors** (Reynolds) : `seek`, `arrive`, `pursue`, `separation`, combinés par pondération — idéaux pour des déplacements fluides.
- **Point d'interception** : résolution du temps de rencontre entre joueur et ballon (équation quadratique sur la vitesse relative).
- **Évaluation de passe/tir** : scoring simple des options (dégagement de la ligne, gain de terrain, angle de tir).

Pas besoin de machine learning : des steering behaviors + FSM donnent une IA crédible et réglable, exactement ce qu'attend un jeu de foot arcade.

---

## 11. Machine à états du jeu

`GameStateMachine` gère le flux global, distinct de la FSM de l'IA :

```
BOOT → MAIN_MENU → MATCH_SETUP → KICKOFF → PLAYING ⇄ PAUSED
                                     ↑          │
                                     │          ├→ GOAL → KICKOFF
                                     │          ├→ HALF_TIME → KICKOFF
                                     └──────────┴→ FULL_TIME → RESULTS → MAIN_MENU
```

Chaque état définit ce qui est mis à jour (ex. en `PAUSED`, la physique gèle mais le menu répond) et ce qui est affiché (le `StackView` QML bascule entre menu, HUD, écrans de transition).

---

## 12. Interface et menu d'accueil

Interface en **Qt Quick Controls** (thème sombre cohérent KDE), superposée à la `View3D` via un `StackView` :

- **Menu principal** : Jouer (1 joueur / 2 joueurs), Options, Quitter. Fond animé (une scène 3D de démo en arrière-plan).
- **Setup de match** : choix des équipes/couleurs de Tux, durée de mi-temps, difficulté IA, mode 2 joueurs (coop / versus).
- **Options** : remapping clavier, volume, qualité graphique (ombres, MSAA), backend RHI.
- **HUD en match** : score, chronomètre, noms d'équipes, jauge de puissance de tir, indicateur du joueur contrôlé (flèche au-dessus du Tux).
- **Menu pause** : Reprendre, Options, Quitter le match.

Navigation entièrement au clavier (focus géré par Qt Quick Controls) pour rester cohérent avec le fait que le jeu se joue sans souris.

---

## 13. Assets et pipeline

| Type | Contenu | Outils / format |
|---|---|---|
| Modèles 3D | Tux joueur (basse poly, ~2–5k tris), ballon, cage, stade | Blender → glTF/`.mesh` (via `balsam`, l'outil Qt Quick 3D) |
| Textures | Peau Tux, pelouse, ballon, panneaux pub | PNG, PBR (baseColor, roughness) |
| Animations | Course, frappe, plongeon gardien | Squelette + skinning glTF, jouées par Qt Quick 3D |
| Sons | Sifflet, foule, frappe, but | WAV/OGG via `QSoundEffect` |

Le mascotte Tux étant sous licence libre, on peut partir d'un modèle existant ou en créer un stylisé. Les assets sont embarqués via le **Qt Resource System** (`.qrc`) pour un binaire autonome. Pour le v1, on peut démarrer avec des **primitives** (capsules/sphères colorées) en attendant les vrais modèles — le moteur ne dépend pas des assets finaux.

---

## 14. Build : CMake + Qt Creator

Qt 6 privilégie CMake. Squelette :

```cmake
cmake_minimum_required(VERSION 3.21)
project(TuxFoot LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Quick Quick3D Multimedia)

qt_add_executable(tuxfoot
    src/main.cpp
    src/core/GameLoop.cpp src/core/Match.cpp src/core/GameStateMachine.cpp
    src/model/Player.cpp src/model/Ball.cpp src/model/Team.cpp src/model/Field.cpp
    src/physics/PhysicsWorld.cpp
    src/ai/AIController.cpp src/ai/Behaviors.cpp
    src/input/InputManager.cpp
    src/bridge/SceneBridge.cpp
)

qt_add_qml_module(tuxfoot
    URI TuxFoot
    VERSION 1.0
    QML_FILES
        qml/main.qml qml/MainMenu.qml qml/PitchView3D.qml
        qml/PlayerNode.qml qml/Hud.qml qml/PauseMenu.qml
    RESOURCES
        assets/textures/grass.png assets/models/ball.mesh
)

target_link_libraries(tuxfoot PRIVATE Qt6::Quick Qt6::Quick3D Qt6::Multimedia)
```

`main.cpp` force OpenGL et lance la scène :

```cpp
int main(int argc, char* argv[]) {
    QGuiApplication app(argc, argv);
    // Backend RHI laissé au défaut : Vulkan sous Linux.
    // (Repli possible si besoin : qputenv("QSG_RHI_BACKEND", "opengl");)

    Match match;
    SceneBridge bridge(&match);
    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty("sceneBridge", &bridge);
    engine.load(QUrl("qrc:/qml/main.qml"));
    return app.exec();
}
```

Le projet s'ouvre directement dans Qt Creator (détection CMake), avec kit Qt 6 + compilateur GCC/Clang d'Arch. Sous Arch, installer aussi les paquets Vulkan (`vulkan-icd-loader` + le driver de la carte, ex. `vulkan-radeon` ou `nvidia-utils`) pour le backend par défaut.

---

## 15. Stratégie de test

- **Tests unitaires du moteur** (Qt Test) : physique (rebond, but, interception), FSM IA (transitions), règles (détection de but, hors-terrain). Le moteur étant découplé de la vue, il se teste sans fenêtre.
- **Mode debug 2D** : une vue overhead simple (points colorés) pour visualiser positions, cibles IA et lignes de passe sans dépendre de la 3D — précieux pour régler l'IA.
- **Playtests** : ressenti des contrôles, équilibrage difficulté, lisibilité caméra.

---

## 16. Feuille de route (jalons)

| Jalon | Contenu | Résultat |
|---|---|---|
| **M0 — Socle** | Projet CMake/Qt Creator, fenêtre Qt Quick 3D, terrain + caméra (backend Vulkan par défaut) | Ça compile et affiche un terrain 3D |
| **M1 — Mouvement** | Un Tux (primitive) déplaçable au clavier, boucle à pas fixe, pont C++↔QML | Un joueur qui bouge |
| **M2 — Ballon** | Physique du ballon, frappe, collision joueur↔ballon, but détecté + score | On marque des buts |
| **M3 — Équipes & IA** | 5v5, sélection auto du joueur contrôlé, IA (chase/pass/shoot), formation | Match jouable 1 joueur vs IA |
| **M4 — 2 joueurs** | Second mapping clavier, modes coop/versus, caméra adaptative | 2 joueurs même écran |
| **M5 — Habillage** | Menus, HUD, options/remapping, sons, transitions (kickoff, mi-temps) | Boucle de jeu complète |
| **M6 — Assets & polish** | Vrais modèles Tux + animations, ombres, stade, équilibrage IA | v1 présentable |

Recommandation : viser M0→M3 en priorité (le cœur jouable), puis itérer sur l'IA et l'habillage.

---

## 17. Risques et alternatives

- **Backend RHI (Vulkan)** : Vulkan est la cible par défaut sous Linux. Si un pilote Vulkan pose problème sur une machine, l'architecture n'en dépend pas : repli immédiat sur OpenGL via `QSG_RHI_BACKEND=opengl`, sans changer une ligne de code de rendu.
- **Performances des ombres** : les shadow maps haute qualité coûtent cher ; prévoir un réglage. Peu d'entités (12 joueurs + ballon) donc marge confortable.
- **Animations skinning** : plus complexes que le reste ; commencer sans animation (glisse) puis ajouter les cycles de course. Non bloquant pour la jouabilité.
- **Équilibrage IA** : le vrai travail de finition. Le mode debug 2D et des paramètres exposés (fichier de config) sont essentiels.
- **Alternative si Qt Quick 3D limite** : passer certaines parties en `QQuick3D` custom geometry ou, en dernier recours, un `QQuickItem` OpenGL natif pour un effet précis — sans remettre en cause le moteur C++.

---

## 18. Synthèse des décisions

1. **Qt 6 + Qt Quick 3D**, rendu via RHI avec **Vulkan** par défaut (repli OpenGL possible).
2. **Architecture MVC** : moteur C++ testable, vue QML passive, pont `SceneBridge`.
3. **Boucle à pas fixe 60 Hz** avec interpolation de rendu.
4. **Physique maison** arcade (pas de moteur externe).
5. **IA = FSM par joueur + tactique d'équipe + steering behaviors**, difficulté réglable, pas de ML.
6. **Contrôles** : deux mappings clavier, sélection auto du joueur, modes coop/versus.
7. **Build CMake**, ouvert dans **Qt Creator**, assets embarqués en `.qrc`, démarrage possible avec des primitives.

---

*Prochaine étape suggérée : générer le squelette du projet (M0/M1) — arborescence, `CMakeLists.txt`, `main.cpp`, `main.qml` et `PitchView3D.qml` — pour ouvrir directement dans Qt Creator et voir le terrain 3D avec un Tux déplaçable.*
