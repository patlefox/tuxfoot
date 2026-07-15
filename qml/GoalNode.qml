import QtQuick
import QtQuick3D

// Une cage de but : deux poteaux + une barre transversale, en primitives.
// Dimensions réglementaires : 7.32 m de large, 2.44 m de haut.
Node {
    id: root
    property real lineX: 0          // position de la ligne de but sur X
    readonly property real halfW: 3.66
    readonly property real height: 2.44
    readonly property real postR: 0.06

    position: Qt.vector3d(lineX, 0, 0)

    // #Cylinder : rayon 50, hauteur 100, axe Y. Facteurs : r/50 et h/100.
    component Bar : Model {
        source: "#Cylinder"
        materials: PrincipledMaterial { baseColor: "#fafafa"; roughness: 0.5 }
    }

    // Poteau gauche.
    Bar {
        position: Qt.vector3d(0, root.height / 2, -root.halfW)
        scale: Qt.vector3d(root.postR / 50, root.height / 100, root.postR / 50)
    }
    // Poteau droit.
    Bar {
        position: Qt.vector3d(0, root.height / 2, root.halfW)
        scale: Qt.vector3d(root.postR / 50, root.height / 100, root.postR / 50)
    }
    // Barre transversale (couchée le long de l'axe Z).
    Bar {
        position: Qt.vector3d(0, root.height, 0)
        eulerRotation.x: 90
        scale: Qt.vector3d(root.postR / 50, (root.halfW * 2) / 100, root.postR / 50)
    }

    // Filets translucides : le but se creuse vers l'extérieur du terrain.
    // depthSign : direction du fond (−1 pour la cage gauche, +1 pour la droite).
    property real depthSign: lineX < 0 ? -1 : 1
    readonly property real depth: 2.0

    component Net : Model {
        source: "#Cube"
        materials: PrincipledMaterial {
            baseColor: Qt.rgba(1, 1, 1, 0.18)
            alphaMode: PrincipledMaterial.Blend
            lighting: PrincipledMaterial.NoLighting
        }
    }

    // Fond du filet.
    Net {
        position: Qt.vector3d(root.depthSign * root.depth, root.height / 2, 0)
        scale: Qt.vector3d(0.02 / 100, root.height / 100, (root.halfW * 2) / 100)
    }
    // Côtés du filet.
    Net {
        position: Qt.vector3d(root.depthSign * root.depth / 2, root.height / 2, -root.halfW)
        scale: Qt.vector3d(root.depth / 100, root.height / 100, 0.02 / 100)
    }
    Net {
        position: Qt.vector3d(root.depthSign * root.depth / 2, root.height / 2, root.halfW)
        scale: Qt.vector3d(root.depth / 100, root.height / 100, 0.02 / 100)
    }
    // Toit du filet.
    Net {
        position: Qt.vector3d(root.depthSign * root.depth / 2, root.height, 0)
        scale: Qt.vector3d(root.depth / 100, 0.02 / 100, (root.halfW * 2) / 100)
    }
}
