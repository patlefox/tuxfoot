import QtQuick
import QtQuick3D

// Marquages blancs du terrain : lignes, rond central, surfaces de réparation,
// points de penalty. Tout en géométrie plate posée juste au-dessus de la
// pelouse (y ≈ 0.02 m). Dimensions réglementaires (terrain 105 × 68 m).
Node {
    id: root
    readonly property real hl: 52.5   // demi-longueur (X)
    readonly property real hw: 34.0   // demi-largeur (Z)
    readonly property real y: 0.03
    readonly property color line: "#f4f4f4"

    // Une ligne : boîte fine (#Cube fait 100 unités) posée à plat.
    // lenX/lenZ en mètres, position (px,pz).
    component Line : Model {
        property real lenX: 1
        property real lenZ: 1
        property real px: 0
        property real pz: 0
        source: "#Cube"
        position: Qt.vector3d(px, root.y, pz)
        scale: Qt.vector3d(lenX / 100, 0.02 / 100, lenZ / 100)
        materials: PrincipledMaterial {
            baseColor: root.line
            lighting: PrincipledMaterial.NoLighting
        }
    }

    readonly property real t: 0.15   // épaisseur des lignes (m)

    // Contour du terrain.
    Line { lenX: 2 * root.hl; lenZ: root.t; pz: -root.hw }
    Line { lenX: 2 * root.hl; lenZ: root.t; pz: root.hw }
    Line { lenX: root.t; lenZ: 2 * root.hw; px: -root.hl }
    Line { lenX: root.t; lenZ: 2 * root.hw; px: root.hl }

    // Ligne médiane.
    Line { lenX: root.t; lenZ: 2 * root.hw }

    // Rond central : disque blanc + disque de pelouse par-dessus = anneau.
    Model {
        source: "#Cylinder"
        position: Qt.vector3d(0, root.y, 0)
        scale: Qt.vector3d(9.15 * 2 / 100, 0.02 / 100, 9.15 * 2 / 100)
        materials: PrincipledMaterial { baseColor: root.line; lighting: PrincipledMaterial.NoLighting }
    }
    Model {
        source: "#Cylinder"
        position: Qt.vector3d(0, root.y + 0.01, 0)
        scale: Qt.vector3d(8.9 * 2 / 100, 0.02 / 100, 8.9 * 2 / 100)
        materials: PrincipledMaterial { baseColor: "#2e8b3d"; lighting: PrincipledMaterial.NoLighting }
    }
    // Point central.
    Model {
        source: "#Cylinder"
        position: Qt.vector3d(0, root.y + 0.02, 0)
        scale: Qt.vector3d(0.3 / 100, 0.02 / 100, 0.3 / 100)
        materials: PrincipledMaterial { baseColor: root.line; lighting: PrincipledMaterial.NoLighting }
    }

    // Surfaces de réparation (16,5 m de profondeur, 40,3 m de large) + points.
    component PenaltyBox : Node {
        property real sign: 1     // +1 = côté droit, -1 = côté gauche
        readonly property real depth: 16.5
        readonly property real halfBox: 20.16
        readonly property real edgeX: root.hl - depth
        // ligne de fond de la surface
        Line { lenX: root.t; lenZ: 2 * parent.halfBox; px: parent.sign * parent.edgeX }
        // côtés
        Line { lenX: parent.depth; lenZ: root.t;
               px: parent.sign * (root.hl - parent.depth / 2); pz: -parent.halfBox }
        Line { lenX: parent.depth; lenZ: root.t;
               px: parent.sign * (root.hl - parent.depth / 2); pz: parent.halfBox }
        // point de penalty (11 m de la ligne)
        Model {
            source: "#Cylinder"
            position: Qt.vector3d(parent.sign * (root.hl - 11.0), root.y + 0.02, 0)
            scale: Qt.vector3d(0.3 / 100, 0.02 / 100, 0.3 / 100)
            materials: PrincipledMaterial { baseColor: root.line; lighting: PrincipledMaterial.NoLighting }
        }
    }

    PenaltyBox { sign: -1 }
    PenaltyBox { sign: 1 }
}
