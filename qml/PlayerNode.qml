import QtQuick
import QtQuick3D

// Un joueur Tux (primitives), positionné par le moteur C++.
// Animation de course procédurale : dandinement + balancier des pieds selon
// la vitesse fournie par le moteur (property speed).
Node {
    id: root

    property real worldX: 0
    property real worldZ: 0
    property real yaw: 0
    property color teamColor: "#e03131"
    property int controlledBy: 0
    property real speed: 0

    property color bodyColor: "#101418"
    property color bellyColor: "#f4f4f4"
    property color beakColor: "#f5a623"

    position: Qt.vector3d(worldX, 0, worldZ)
    eulerRotation.y: yaw

    readonly property real s: 1 / 50
    readonly property bool moving: speed > 0.5

    // Phase d'animation : oscille entre -1 et 1 quand le joueur se déplace.
    property real stride: 0
    SequentialAnimation on stride {
        running: root.moving
        loops: Animation.Infinite
        alwaysRunToEnd: true
        NumberAnimation { from: -1; to: 1; duration: 240; easing.type: Easing.InOutSine }
        NumberAnimation { from: 1; to: -1; duration: 240; easing.type: Easing.InOutSine }
    }
    // Retour au repos quand on s'arrête.
    Behavior on stride { enabled: !root.moving; NumberAnimation { duration: 120 } }

    // Corps qui se dandine légèrement (rotation de roulis) + petit rebond.
    Node {
        eulerRotation.z: root.stride * 5
        y: Math.abs(root.stride) * 0.06

        Model {
            source: "#Sphere"
            position: Qt.vector3d(0, 0.8, 0)
            scale: Qt.vector3d(0.72 * root.s, 1.0 * root.s, 0.6 * root.s)
            materials: PrincipledMaterial { baseColor: root.bodyColor; roughness: 0.6 }
        }
        Model {
            source: "#Cylinder"
            position: Qt.vector3d(0, 0.9, 0)
            scale: Qt.vector3d(0.78 * root.s, 0.45 * (1 / 100), 0.66 * root.s)
            materials: PrincipledMaterial { baseColor: root.teamColor; roughness: 0.5 }
        }
        Model {
            source: "#Sphere"
            position: Qt.vector3d(0, 0.72, 0.16)
            scale: Qt.vector3d(0.46 * root.s, 0.72 * root.s, 0.42 * root.s)
            materials: PrincipledMaterial { baseColor: root.bellyColor; roughness: 0.6 }
        }
        Model {
            source: "#Sphere"
            position: Qt.vector3d(0, 1.5, 0)
            scale: Qt.vector3d(0.44 * root.s, 0.44 * root.s, 0.44 * root.s)
            materials: PrincipledMaterial { baseColor: root.bodyColor; roughness: 0.6 }
        }
        Model {
            source: "#Cone"
            position: Qt.vector3d(0, 1.46, 0.42)
            eulerRotation.x: 90
            scale: Qt.vector3d(0.14 * root.s, 0.22 * root.s, 0.14 * root.s)
            materials: PrincipledMaterial { baseColor: root.beakColor; roughness: 0.5 }
        }
    }

    // Pieds palmés : avancent/reculent en opposition de phase (marche).
    Node {
        x: -0.18
        z: root.stride * 0.28
        Model {
            source: "#Sphere"
            position: Qt.vector3d(0, 0.06, 0)
            scale: Qt.vector3d(0.18 * root.s, 0.06 * root.s, 0.28 * root.s)
            materials: PrincipledMaterial { baseColor: root.beakColor; roughness: 0.5 }
        }
    }
    Node {
        x: 0.18
        z: -root.stride * 0.28
        Model {
            source: "#Sphere"
            position: Qt.vector3d(0, 0.06, 0)
            scale: Qt.vector3d(0.18 * root.s, 0.06 * root.s, 0.28 * root.s)
            materials: PrincipledMaterial { baseColor: root.beakColor; roughness: 0.5 }
        }
    }

    // Repère du joueur contrôlé : flèche jaune (J1) ou cyan (J2).
    Model {
        visible: root.controlledBy > 0
        source: "#Cone"
        position: Qt.vector3d(0, 2.35, 0)
        eulerRotation.x: 180
        scale: Qt.vector3d(0.18 * root.s, 0.18 * root.s, 0.18 * root.s)
        materials: PrincipledMaterial {
            baseColor: root.controlledBy === 2 ? "#22d3ee" : "#ffd23f"
            lighting: PrincipledMaterial.NoLighting
        }
    }
}
