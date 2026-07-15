import QtQuick

// Affichage en cours de match : score, chrono, et messages de transition
// (coup d'envoi, pause, mi-temps, fin de match) selon game.phase.
// Phases : 1=Kickoff, 2=Playing, 3=Paused, 4=HalfTime, 5=FullTime.
Item {
    id: root

    function fmt(s) {
        var m = Math.floor(s / 60);
        var ss = s % 60;
        return m + ":" + (ss < 10 ? "0" : "") + ss;
    }

    // Noms d'équipe : le joueur nomme la sienne ; l'équipe B est « Ordinateur »
    // (ou « Bleu » en mode versus, où elle est humaine).
    readonly property string teamAName:
        (keys.revision, keys.teamName.length > 0 ? keys.teamName : i18n.t("team_red"))
    readonly property string teamBName:
        (keys.revision, keys.teamName2.length > 0 ? keys.teamName2
            : (game.mode === 2 ? i18n.t("team_blue") : i18n.t("team_cpu")))

    readonly property string winner:
        game.scoreA > game.scoreB ? teamAName + " " + i18n.t("wins_suffix") :
        game.scoreB > game.scoreA ? teamBName + " " + i18n.t("wins_suffix") : i18n.t("draw")

    // Score + chrono en haut au centre.
    Column {
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.top: parent.top
        anchors.topMargin: 14
        spacing: 4

        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            color: "white"
            font.pixelSize: 32
            font.bold: true
            style: Text.Outline
            styleColor: "#000000"
            text: root.teamAName + "  " + game.scoreA + "  –  " + game.scoreB + "  " + root.teamBName
        }
        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            color: "#ffd23f"
            font.pixelSize: 18
            style: Text.Outline
            styleColor: "#000000"
            text: i18n.t("half") + " " + game.half + "   ·   " + root.fmt(game.timeLeft)
        }
    }

    // Message central de transition.
    Text {
        anchors.centerIn: parent
        horizontalAlignment: Text.AlignHCenter
        color: "white"
        font.pixelSize: 44
        font.bold: true
        style: Text.Outline
        styleColor: "#000000"
        visible: text.length > 0
        text: {
            switch (game.phase) {
            case 1: return i18n.t("kickoff");
            case 3: return i18n.t("pause_msg");
            case 4: return i18n.t("half") + "\n\n" + game.scoreA + " – " + game.scoreB;
            // case 5 (fin de match) : géré par la célébration de victoire ci-dessous.
            default: return "";
            }
        }
    }

    // Effet de but : flash doré + "BUT !" qui rebondit (phase 6 = Goal).
    Item {
        anchors.fill: parent
        visible: game.phase === 6

        Rectangle {
            anchors.fill: parent
            color: "#ffd23f"
            opacity: 0
            SequentialAnimation on opacity {
                running: parent.visible
                loops: Animation.Infinite
                NumberAnimation { from: 0.35; to: 0.0; duration: 450 }
                PauseAnimation { duration: 200 }
            }
        }

        Text {
            anchors.centerIn: parent
            text: i18n.t("goal")
            color: "white"
            font.pixelSize: 130
            font.bold: true
            style: Text.Outline
            styleColor: "#000000"

            SequentialAnimation on scale {
                running: parent.visible
                loops: Animation.Infinite
                NumberAnimation { from: 0.5; to: 1.15; duration: 350; easing.type: Easing.OutBack }
                NumberAnimation { from: 1.15; to: 1.0; duration: 250 }
                PauseAnimation { duration: 250 }
            }
            SequentialAnimation on rotation {
                running: parent.visible
                loops: Animation.Infinite
                NumberAnimation { from: -6; to: 6; duration: 300; easing.type: Easing.InOutSine }
                NumberAnimation { from: 6; to: -6; duration: 300; easing.type: Easing.InOutSine }
            }
        }

        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.top: parent.verticalCenter
            anchors.topMargin: 100
            text: root.teamAName + "  " + game.scoreA + "  –  " + game.scoreB + "  " + root.teamBName
            color: "#ffd23f"
            font.pixelSize: 34
            font.bold: true
            style: Text.Outline
            styleColor: "#000000"
        }
    }

    // Jauge de puissance de frappe (apparaît quand on charge un tir).
    Rectangle {
        id: powerBar
        visible: game.shotCharge > 0.01
        width: 260; height: 18; radius: 9
        color: "#00000080"
        border.color: "white"; border.width: 1
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 26

        Rectangle {
            anchors.left: parent.left
            anchors.verticalCenter: parent.verticalCenter
            anchors.leftMargin: 3
            height: parent.height - 6
            radius: 6
            width: (parent.width - 6) * game.shotCharge
            // vert → jaune → rouge selon la puissance
            color: Qt.hsva((1 - game.shotCharge) * 0.33, 0.85, 0.95, 1)
        }
    }

    // Célébration de fin de match (phase 5 = FullTime) : confettis + message.
    Item {
        id: fulltime
        anchors.fill: parent
        visible: game.phase === 5

        readonly property bool draw: game.scoreA === game.scoreB
        readonly property string winnerName: game.scoreA > game.scoreB ? root.teamAName : root.teamBName
        readonly property color winnerColor:
            draw ? "#ffd23f" : (game.scoreA > game.scoreB ? "#ff5a5a" : "#4da3ff")

        // Voile sombre pour faire ressortir le message.
        Rectangle { anchors.fill: parent; color: "#000000"; opacity: 0.45 }

        // Confettis qui tombent.
        Repeater {
            model: 70
            Rectangle {
                readonly property var pal: ["#e03131", "#1c7ed6", "#ffd23f",
                                            "#2f9e44", "#ffffff", "#e08a1c", "#22d3ee"]
                width: 7 + Math.random() * 6
                height: 10 + Math.random() * 8
                radius: 2
                color: pal[index % pal.length]
                x: Math.random() * fulltime.width
                y: -30
                rotation: Math.random() * 360
                opacity: 0.95
                NumberAnimation on y {
                    running: fulltime.visible
                    loops: Animation.Infinite
                    from: -30 - Math.random() * 300
                    to: fulltime.height + 30
                    duration: 2200 + Math.random() * 2600
                }
                RotationAnimation on rotation {
                    running: fulltime.visible
                    loops: Animation.Infinite
                    from: 0; to: 360
                    duration: 1200 + Math.random() * 1500
                }
            }
        }

        Column {
            anchors.centerIn: parent
            spacing: 18

            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                text: "🏆"
                font.pixelSize: 90
                visible: !fulltime.draw
            }
            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                text: fulltime.draw ? i18n.t("draw")
                    : fulltime.winnerName + "  " + i18n.t("wins_suffix")
                color: fulltime.winnerColor
                font.pixelSize: 72; font.bold: true
                style: Text.Outline; styleColor: "#000000"
                SequentialAnimation on scale {
                    running: fulltime.visible
                    loops: Animation.Infinite
                    NumberAnimation { from: 0.85; to: 1.1; duration: 500; easing.type: Easing.OutBack }
                    NumberAnimation { from: 1.1; to: 1.0; duration: 350 }
                    PauseAnimation { duration: 400 }
                }
            }
            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                text: root.teamAName + "  " + game.scoreA + "  –  " + game.scoreB + "  " + root.teamBName
                color: "white"; font.pixelSize: 40; font.bold: true
                style: Text.Outline; styleColor: "#000000"
            }
            Item { width: 1; height: 10 }
            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                text: i18n.t("menu_to")
                color: "#cbd5e1"; font.pixelSize: 22
            }
        }
    }

    // Rappel des commandes en bas à gauche pendant le jeu.
    Text {
        anchors.left: parent.left
        anchors.bottom: parent.bottom
        anchors.margins: 14
        color: "white"
        font.pixelSize: 14
        style: Text.Outline
        styleColor: "#000000"
        visible: game.phase === 1 || game.phase === 2
        text: i18n.t("controls")
    }
}
