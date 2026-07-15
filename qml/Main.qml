import QtQuick
import QtQuick.Window

// Fenêtre principale : scène 3D + menu d'accueil + HUD, orchestrés par la
// phase de jeu du moteur C++ (game.phase). Le clavier est routé selon la phase.
// Phases : 0=Menu, 1=Kickoff, 2=Playing, 3=Paused, 4=HalfTime, 5=FullTime.
Window {
    id: root
    width: 1600
    height: 900
    minimumWidth: 1024
    minimumHeight: 640
    visible: true
    visibility: Window.Maximized   // maximisée si le gestionnaire de fenêtres le permet
    title: qsTr("TuxFoot")

    property int selectedMode: 0
    property int selectedDifficulty: 1       // 0=Facile, 1=Normal, 2=Difficile
    // Durée par mi-temps = durée totale (minutes) / 2, en secondes.
    readonly property int halfSeconds: Math.round(keys.matchMinutes * 60 / 2)

    PitchView3D {
        anchors.fill: parent
    }

    Hud {
        anchors.fill: parent
        visible: game.phase !== 0
    }

    MainMenu {
        id: menu
        anchors.fill: parent
        visible: game.phase === 0
        selectedMode: root.selectedMode
        selectedDifficulty: root.selectedDifficulty
        onChooseMode: (m) => root.selectedMode = m
        onChooseDifficulty: (d) => root.selectedDifficulty = d
        onStart: {
            keyHandler.forceActiveFocus();   // valide la saisie du nom + focus jeu
            game.startMatch(root.selectedMode, root.halfSeconds, root.selectedDifficulty);
        }
    }

    // Routage clavier selon la phase.
    Item {
        id: keyHandler
        anchors.fill: parent
        focus: true

        Keys.onPressed: (event) => {
            if (event.isAutoRepeat)
                return;
            const k = event.key;

            if (game.phase === 0) {                     // MENU (souris)
                // Seule exception clavier : la capture d'une touche à réaffecter
                // sur la page de configuration des touches.
                if (menu.capturing) {
                    if (k === Qt.Key_Escape) menu.cancelCapture();
                    else menu.applyKey(k);
                }
                // Le reste du menu se pilote à la souris.
                return;
            }

            // EN MATCH
            if (k === Qt.Key_Escape) { game.returnToMenu(); return; }
            if (k === Qt.Key_P) { game.togglePause(); return; }
            if ((game.phase === 4 || game.phase === 5)
                && (k === Qt.Key_Return || k === Qt.Key_Enter || k === Qt.Key_Space)) {
                game.continueGame();
                return;
            }
            game.setKey(k, true);                        // déplacement / tir
        }

        Keys.onReleased: (event) => {
            if (!event.isAutoRepeat)
                game.setKey(event.key, false);
        }
    }
}
