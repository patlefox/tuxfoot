import QtQuick
import QtQuick3D

// Décor de stade. Chaque tribune = une structure MÉTAL (cube) surmontée d'un
// plan incliné habillé de la texture de foule (le gradin garni). La texture
// n'est appliquée que sur ce plan, avec un placage UV correct (pas d'étalement).
// Pas de tribune du côté caméra (+Z) pour ne jamais masquer la vue.
Node {
    id: root
    readonly property real hl: 52.5
    readonly property real hw: 34.0

    // --- Tribune à gradins : marches étagées qui montent en s'éloignant du
    // terrain. Chaque marche a une contremarche garnie de foule (face +Z) et un
    // dessus métal. Complétée d'un mur de fond et d'un toit en surplomb. ---
    component Stand : Node {
        id: st
        property real length: 100
        property int rows: 9
        property real rowRise: 1.5     // hauteur d'une marche
        property real rowDepth: 1.7    // profondeur d'une marche
        property real frontZ: 7        // bord avant (côté terrain)
        property real baseY: 0.6

        Repeater3D {
            model: st.rows
            Node {
                required property int index
                readonly property real yy: st.baseY + index * st.rowRise
                readonly property real zz: st.frontZ - index * st.rowDepth

                // Contremarche garnie de spectateurs (face visible vers +Z).
                Model {
                    source: "#Cube"
                    position: Qt.vector3d(0, yy + st.rowRise / 2, zz)
                    scale: Qt.vector3d(st.length / 100, st.rowRise / 100, 0.12 / 100)
                    materials: PrincipledMaterial {
                        lighting: PrincipledMaterial.NoLighting
                        baseColorMap: Texture {
                            source: "../textures/crowd.png"
                            tilingModeHorizontal: Texture.Repeat
                            tilingModeVertical: Texture.Repeat
                            scaleU: st.length / 9
                            scaleV: 0.5
                        }
                    }
                }
                // Dessus de marche (métal).
                Model {
                    source: "#Cube"
                    position: Qt.vector3d(0, yy, zz - st.rowDepth / 2)
                    scale: Qt.vector3d(st.length / 100, 0.18 / 100, st.rowDepth / 100)
                    materials: PrincipledMaterial { baseColor: "#9aa0a8"; metalness: 0.6; roughness: 0.55 }
                }
            }
        }

        // Mur de fond.
        Model {
            source: "#Cube"
            position: Qt.vector3d(0, st.baseY + st.rows * st.rowRise / 2,
                                  st.frontZ - st.rows * st.rowDepth)
            scale: Qt.vector3d(st.length / 100, (st.rows * st.rowRise) / 100, 0.4 / 100)
            materials: PrincipledMaterial { baseColor: "#7d838b"; metalness: 0.5; roughness: 0.6 }
        }
        // Toit en surplomb.
        Model {
            source: "#Cube"
            eulerRotation.x: 8
            position: Qt.vector3d(0, st.baseY + st.rows * st.rowRise + 1.4,
                                  st.frontZ - st.rows * st.rowDepth / 2)
            scale: Qt.vector3d((st.length + 2) / 100, 0.3 / 100,
                               (st.rows * st.rowDepth + 3) / 100)
            materials: PrincipledMaterial { baseColor: "#5c626c"; metalness: 0.7; roughness: 0.45 }
        }
    }

    // --- Panneau publicitaire (texte rendu en texture). ---
    component AdBoard : Model {
        id: ab
        property string label: ""
        property color bg: "#0f1420"
        property color fg: "#ffd23f"
        source: "#Cube"
        scale: Qt.vector3d(9.0 / 100, 1.3 / 100, 0.15 / 100)
        materials: PrincipledMaterial {
            lighting: PrincipledMaterial.NoLighting
            baseColorMap: Texture {
                sourceItem: Rectangle {
                    width: 720; height: 104
                    color: ab.bg
                    Text {
                        anchors.centerIn: parent
                        text: ab.label
                        color: ab.fg
                        font.pixelSize: 54
                        font.bold: true
                    }
                }
            }
        }
    }

    // Tribune touche opposée (côté -Z) : gradins face au terrain (+Z).
    Stand {
        position: Qt.vector3d(0, 0, -(root.hw + 13))
        length: 122; rows: 10
    }
    // Tribune derrière le but gauche : gradins tournés vers +X.
    Stand {
        position: Qt.vector3d(-(root.hl + 13), 0, 0)
        eulerRotation.y: 90
        length: 80; rows: 9
    }
    // Tribune derrière le but droit : gradins tournés vers -X.
    Stand {
        position: Qt.vector3d(root.hl + 13, 0, 0)
        eulerRotation.y: -90
        length: 80; rows: 9
    }

    // Panneaux publicitaires le long des deux touches (bas, ne masquent pas).
    readonly property var ads: [
        "LIBRE EXPERT", "Vive le Libre", "GNU/Linux", "Tux Powered",
        "Arch Linux", "Dolibarr", "KDE", "LIBRE EXPERT"
    ]

    Repeater3D {
        model: root.ads.length
        AdBoard {
            label: root.ads[index]
            readonly property bool front: index % 2 === 0
            readonly property int slot: Math.floor(index / 2)
            position: Qt.vector3d(-34 + slot * 22.7,
                                  0.65,
                                  front ? (root.hw + 1.6) : -(root.hw + 1.6))
        }
    }
}
