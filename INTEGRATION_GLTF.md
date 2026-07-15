# Intégrer un vrai modèle Tux (glTF) — et finitions restantes

Le jeu affiche pour l'instant un Tux construit à partir de primitives Qt Quick 3D
(`PlayerNode.qml`). C'est volontaire : aucune dépendance à un asset binaire, donc
le projet compile toujours. Ce document explique comment remplacer ce placeholder
par un vrai modèle 3D animé quand tu l'auras, sans toucher au moteur.

## 1. Préparer le modèle dans Blender

1. Modélise (ou récupère) un Tux basse résolution : viser **2 000 à 5 000 triangles**.
   Le modèle officiel de Tux est sous licence libre et peut servir de base.
2. Oriente-le **face vers +Z** et pose-le sur le sol (pieds à `y = 0`), à l'échelle
   **1 unité = 1 mètre** (hauteur ≈ 1,7 m). C'est la convention du moteur.
3. Ajoute un squelette (armature) simple et au moins ces animations :
   `idle`, `run`, `kick`. Les animations glTF sont lues par Qt Quick 3D.
4. Exporte en **glTF 2.0** : `Fichier > Exporter > glTF 2.0 (.glb/.gltf)`.
   Coche « Inclure les animations ».

## 2. Convertir pour Qt Quick 3D avec `balsam`

Qt fournit l'outil **balsam** qui transforme un glTF en composant QML optimisé :

```bash
balsam -o assets/generated assets/models/tux.glb
```

Cela génère un fichier `Tux.qml` (un `Node` prêt à l'emploi) et les meshes/textures
associés. Ajoute-les au module QML dans `CMakeLists.txt` (section `QML_FILES` /
`RESOURCES`).

> Alternative sans balsam : charger directement le mesh avec
> `Model { source: "asset.mesh" }`, mais balsam gère matériaux et hiérarchie
> automatiquement.

## 3. Brancher le modèle dans `PlayerNode.qml`

`PlayerNode` reçoit déjà tout ce qu'il faut du moteur : `worldX`, `worldZ`, `yaw`,
`teamColor`, `controlledBy` et **`speed`**. Il suffit de remplacer les primitives
par le modèle importé et de piloter ses animations avec ces propriétés :

```qml
Node {
    id: root
    property real worldX: 0
    property real worldZ: 0
    property real yaw: 0
    property color teamColor: "#e03131"
    property int controlledBy: 0
    property real speed: 0

    position: Qt.vector3d(worldX, 0, worldZ)
    eulerRotation.y: yaw

    Tux {                      // composant généré par balsam
        // Teinte le maillot avec la couleur d'équipe si le matériau le permet.
        // Choix de l'animation selon la vitesse fournie par le moteur :
        //   speed > 0.5  -> "run", sinon "idle".
        // (l'API exacte dépend du composant généré : AnimationController /
        //  TimelineAnimation associés au node importé.)
    }

    // Conserver le repère du joueur contrôlé (flèche jaune/cyan).
}
```

Le reste du jeu (physique, IA, caméra, HUD) est totalement indépendant du rendu :
**aucune autre modification n'est nécessaire**. On peut même garder les deux
versions (primitives / glTF) et basculer via une propriété.

## 4. Finitions encore possibles

- **Effet (spin) du ballon** : ajouter une composante de rotation à la frappe pour
  des trajectoires courbes (dans `GameWorld::resolvePossession` / `updateBall`).
- **Règles avancées** : hors-jeu, touches et corners (aujourd'hui le ballon
  rebondit sur les lignes), fautes et tacles.
- **Passe manuelle** : distinguer passe (touche dédiée, puissance dosée) et tir.
- **Textures** : pelouse rayée, panneaux publicitaires texturés, foule.
- **Audio** : ambiance de foule en boucle, commentaire, en plus des effets ponctuels.
- **Réglages** : menu d'options pour le remappage clavier et le volume (le moteur
  d'entrées `InputManager` est déjà centralisé pour ça).
- **Équilibrage IA** : les paramètres par difficulté sont dans
  `AIController::setDifficulty` (bruit de visée, pressing, portée de tir, sprint).
