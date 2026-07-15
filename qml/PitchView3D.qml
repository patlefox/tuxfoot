import QtQuick
import QtQuick3D

// Scène 3D (M0 + M1) : terrain vert, lumière, caméra "vue télé", ballon
// placeholder au centre, et un Tux joueur piloté par le moteur C++.
// Aucune dépendance à un fichier d'asset externe : tout utilise les meshes
// intégrés de Qt Quick 3D (#Rectangle, #Sphere).
//
// Repère : terrain dans le plan XZ, altitude sur Y. Origine = rond central.
// Dimensions approximatives d'un terrain : 105 m (X) x 68 m (Z).
// 1 unité = 1 mètre.
View3D {
    id: view

    // Environnement : couleur de fond (ciel) + antialiasing.
    environment: SceneEnvironment {
        clearColor: "#87b7e0"                    // bleu ciel
        backgroundMode: SceneEnvironment.Color
        antialiasingMode: SceneEnvironment.MSAA
        antialiasingQuality: SceneEnvironment.High
    }

    // --- Caméra "vue télé" adaptative : position/inclinaison calculées par le
    // moteur C++ (suit le ballon et les joueurs contrôlés, dézoome si besoin).
    PerspectiveCamera {
        id: camera
        position: Qt.vector3d(game.camX, game.camY, game.camZ)
        eulerRotation.x: game.camPitch
        fieldOfView: 55
        clipFar: 1000
    }

    // --- Soleil de midi : quasiment à la verticale, légèrement incliné pour
    // que les joueurs projettent une ombre courte et nette au sol.
    DirectionalLight {
        eulerRotation.x: -78          // proche du zénith (midi)
        eulerRotation.y: -18
        brightness: 1.05
        castsShadow: true
        shadowMapQuality: Light.ShadowMapQualityHigh
        shadowFactor: 82              // ombres bien marquées
        shadowMapFar: 320             // couvre tout le terrain
        shadowBias: 6
    }

    // Lumière d'ambiance douce pour déboucher les ombres (sans les effacer).
    DirectionalLight {
        eulerRotation.x: 70
        brightness: 0.20
        castsShadow: false
    }

    // --- Sol sableux tout autour du stade : comble le vide sous l'horizon
    // (sinon on voit le ciel bleu partout autour du terrain).
    Model {
        source: "#Rectangle"
        eulerRotation.x: -90
        position: Qt.vector3d(0, -0.15, 0)
        scale: Qt.vector3d(600 / 100, 600 / 100, 1)
        materials: PrincipledMaterial { baseColor: "#ddd0ab"; roughness: 1.0 }  // sable clair
    }

    // --- Anneau façon piste d'athlétisme (ocre) entre le terrain et les tribunes.
    Model {
        source: "#Rectangle"
        eulerRotation.x: -90
        position: Qt.vector3d(0, -0.05, 0)
        scale: Qt.vector3d(150 / 100, 112 / 100, 1)
        materials: PrincipledMaterial { baseColor: "#c9a878"; roughness: 1.0 }  // sable ocre
    }

    // --- Terrain : le mesh intégré #Rectangle (100x100, plan XY) mis à plat
    // dans le plan XZ par une rotation de -90° autour de X, puis mis à l'échelle.
    Model {
        source: "#Rectangle"
        eulerRotation.x: -90
        scale: Qt.vector3d(105 / 100, 68 / 100, 1)   // 105 m x 68 m
        materials: PrincipledMaterial {
            roughness: 0.98
            // Pelouse « tondue » : bandes vertes alternées rendues en texture.
            baseColorMap: Texture {
                sourceItem: Column {
                    width: 64
                    height: 1024
                    Repeater {
                        model: 16
                        Rectangle {
                            width: 64
                            height: 64
                            color: index % 2 === 0 ? "#2f9a45" : "#268038"
                        }
                    }
                }
            }
        }
    }

    // --- Marquages du terrain (lignes, rond central, surfaces).
    PitchMarkings {}

    // --- Décor de stade (tribunes, panneaux).
    StadiumNode {}

    // --- Cages de but aux deux extrémités (x = ±52.5 m).
    GoalNode { lineX: -52.5 }
    GoalNode { lineX: 52.5 }

    // --- Ballon : position fournie par le moteur C++ (physique + rebonds).
    Model {
        source: "#Sphere"
        // #Sphere a un rayon de 50 unités : on le réduit à ~0.22 m de rayon.
        scale: Qt.vector3d(0.22 / 50, 0.22 / 50, 0.22 / 50)
        position: Qt.vector3d(game.ballX, game.ballY, game.ballZ)
        materials: PrincipledMaterial {
            baseColor: "#f5f5f5"
            roughness: 0.4
        }
    }

    // --- Les 10 joueurs (2 équipes) instanciés depuis le modèle C++.
    Repeater3D {
        model: game.players
        delegate: PlayerNode {
            worldX: model.posX
            worldZ: model.posZ
            yaw: model.yaw
            teamColor: model.teamColor
            controlledBy: model.controlledBy
            speed: model.speed
        }
    }
}
