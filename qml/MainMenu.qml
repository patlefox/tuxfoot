import QtQuick

// Menu d'accueil : page principale (mode, difficulté, boutons) et page de
// configuration des touches (sauvegardée en JSON via l'objet "keys").
Item {
    id: root
    property int selectedMode: 0
    property int selectedDifficulty: 1
    signal chooseMode(int m)
    signal chooseDifficulty(int d)
    signal start()

    property string page: "main"          // "main" | "keys"

    // Capture d'une touche : action en attente d'affectation.
    property int capturePlayer: 0
    property string captureAction: ""
    readonly property bool capturing: captureAction !== ""
    function beginCapture(pl, act) { capturePlayer = pl; captureAction = act; }
    function applyKey(code) {
        if (captureAction !== "")
            keys.setKey(capturePlayer, captureAction, code);
        captureAction = "";
    }
    function cancelCapture() { captureAction = ""; }

    readonly property var modeNames: [
        i18n.t("mode_1p"), i18n.t("mode_coop"), i18n.t("mode_versus")
    ]
    readonly property var diffNames: [
        i18n.t("diff_easy"), i18n.t("diff_normal"), i18n.t("diff_hard")
    ]
    readonly property var actions: ["up", "down", "left", "right", "sprint", "kick"]
    readonly property var actionLabels: ({
        "up": i18n.t("act_up"), "down": i18n.t("act_down"), "left": i18n.t("act_left"),
        "right": i18n.t("act_right"), "sprint": i18n.t("act_sprint"), "kick": i18n.t("act_kick")
    })

    // Mise à l'échelle automatique pour tenir dans la fenêtre (basses résolutions).
    // Chaque page se réduit selon son propre contenu, jamais au-delà de 1.
    readonly property real mainScale: Math.min(1.0,
        (width - 40) / Math.max(1, mainCol.width + 110),
        (height - 40) / Math.max(1, mainCol.height + 90))
    readonly property real keysScale: Math.min(1.0,
        (width - 40) / Math.max(1, keysCol.width + 80),
        (height - 40) / Math.max(1, keysCol.height + 80))

    // Fond élégant : dégradé profond, sobre.
    Rectangle {
        anchors.fill: parent
        gradient: Gradient {
            GradientStop { position: 0.0;  color: "#12283a" }
            GradientStop { position: 0.55; color: "#0b1622" }
            GradientStop { position: 1.0;  color: "#05090f" }
        }
    }
    // Bande de pelouse au sol (horizon).
    Rectangle {
        anchors.left: parent.left; anchors.right: parent.right; anchors.bottom: parent.bottom
        height: parent.height * 0.26
        gradient: Gradient {
            GradientStop { position: 0.0; color: "#123d29" }
            GradientStop { position: 1.0; color: "#0a2417" }
        }
    }
    Rectangle {   // fine ligne d'horizon lumineuse
        anchors.left: parent.left; anchors.right: parent.right
        anchors.bottom: parent.bottom; anchors.bottomMargin: parent.height * 0.26
        height: 2; color: "#2f6b47"; opacity: 0.6
    }

    // Décor : Tux (bas-gauche) et ballon (bas-droite), posés au sol.
    // Masqués quand la fenêtre est trop étroite (sinon recouverts par la carte).
    Image {
        source: "../icons/tux.png"
        visible: root.width >= 1200
        height: Math.min(400, root.height * 0.44)
        fillMode: Image.PreserveAspectFit
        anchors.left: parent.left; anchors.bottom: parent.bottom
        anchors.leftMargin: 32; anchors.bottomMargin: 4
    }
    Image {
        source: "../icons/ball.png"
        visible: root.width >= 1200
        height: Math.min(180, root.height * 0.2)
        fillMode: Image.PreserveAspectFit
        anchors.right: parent.right; anchors.bottom: parent.bottom
        anchors.rightMargin: 60; anchors.bottomMargin: 6
    }

    // Ombre portée + carte du menu.
    Rectangle {
        visible: root.page === "main"
        anchors.fill: menuCard; anchors.margins: -7
        radius: 26; color: "#000000"; opacity: 0.33
        scale: root.mainScale
    }
    Rectangle {
        id: menuCard
        visible: root.page === "main"
        anchors.centerIn: mainCol
        width: mainCol.width + 100
        height: mainCol.height + 64
        scale: root.mainScale
        radius: 22
        border.color: "#33507a"; border.width: 1
        gradient: Gradient {
            GradientStop { position: 0.0; color: "#152234" }
            GradientStop { position: 1.0; color: "#0b1420" }
        }
        // liseré doré en haut de la carte
        Rectangle {
            anchors.top: parent.top; anchors.left: parent.left; anchors.right: parent.right
            anchors.margins: 2
            height: 4; radius: 2
            gradient: Gradient {
                orientation: Gradient.Horizontal
                GradientStop { position: 0.0; color: "#c88f22" }
                GradientStop { position: 0.5; color: "#ffd23f" }
                GradientStop { position: 1.0; color: "#c88f22" }
            }
        }
    }

    // --- Bouton réutilisable (léger dégradé + survol) ---
    component Btn : Rectangle {
        property string label: ""
        property color bg: "#22304a"
        signal clicked()
        width: 300; height: 44; radius: 10
        gradient: Gradient {
            GradientStop { position: 0.0; color: ma.containsMouse ? Qt.lighter(bg, 1.4) : Qt.lighter(bg, 1.15) }
            GradientStop { position: 1.0; color: ma.containsMouse ? Qt.lighter(bg, 1.12) : bg }
        }
        border.color: Qt.lighter(bg, 1.6); border.width: ma.containsMouse ? 2 : 1
        Text { anchors.centerIn: parent; color: "white"; font.pixelSize: 19; font.bold: true; text: label }
        MouseArea { id: ma; anchors.fill: parent; hoverEnabled: true; onClicked: parent.clicked() }
    }

    // ======================= PAGE PRINCIPALE =======================
    Column {
        id: mainCol
        visible: root.page === "main"
        anchors.centerIn: parent
        scale: root.mainScale
        spacing: 8

        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            text: "TuxFoot"
            color: "#ffd23f"; font.pixelSize: 56; font.bold: true
            style: Text.Outline; styleColor: "#06202f"
        }
        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            text: i18n.t("subtitle"); color: "#dfe8f0"; font.pixelSize: 20
        }
        Rectangle {
            anchors.horizontalCenter: parent.horizontalCenter
            width: 140; height: 3; radius: 2; color: "#ffd23f"; opacity: 0.85
        }

        Item { width: 1; height: 6 }

        // === Réglages disposés en LARGE : trois colonnes côte à côte ===
        Row {
            anchors.horizontalCenter: parent.horizontalCenter
            spacing: 48

            // --- Colonne 1 : noms des équipes + validation ---
            Column {
                spacing: 8
                Row {
                    spacing: 16
                    Column {
                        spacing: 4
                        Text { text: i18n.t("team_name"); color: "#ffd23f"; font.pixelSize: 14 }
                        Rectangle {
                            width: 170; height: 38; radius: 8; color: "#12203a"
                            border.color: name1.activeFocus ? "#ffd23f" : "#3a4a63"; border.width: 2
                            TextInput {
                                id: name1
                                anchors.fill: parent; anchors.margins: 9
                                verticalAlignment: TextInput.AlignVCenter
                                color: "white"; font.pixelSize: 18; clip: true; maximumLength: 16
                                text: keys.teamName
                                onEditingFinished: keys.setTeamName(text)
                                Text {
                                    anchors.fill: parent; verticalAlignment: Text.AlignVCenter
                                    color: "#6b7a90"; font.pixelSize: 18; text: i18n.t("team_red")
                                    visible: name1.text.length === 0 && !name1.activeFocus
                                }
                            }
                        }
                    }
                    Column {
                        spacing: 4
                        Text { text: i18n.t("team_name2"); color: "#22d3ee"; font.pixelSize: 14 }
                        Rectangle {
                            width: 170; height: 38; radius: 8; color: "#12203a"
                            border.color: name2.activeFocus ? "#22d3ee" : "#3a4a63"; border.width: 2
                            TextInput {
                                id: name2
                                anchors.fill: parent; anchors.margins: 9
                                verticalAlignment: TextInput.AlignVCenter
                                color: "white"; font.pixelSize: 18; clip: true; maximumLength: 16
                                text: keys.teamName2
                                onEditingFinished: keys.setTeamName2(text)
                                Text {
                                    anchors.fill: parent; verticalAlignment: Text.AlignVCenter
                                    color: "#6b7a90"; font.pixelSize: 18; text: i18n.t("team_cpu")
                                    visible: name2.text.length === 0 && !name2.activeFocus
                                }
                            }
                        }
                    }
                }
                Btn {
                    width: 356; height: 38
                    label: i18n.t("btn_validate")
                    onClicked: {
                        keys.setTeamName(name1.text);
                        keys.setTeamName2(name2.text);
                        name1.focus = false; name2.focus = false;
                    }
                }
            }

            // --- Colonne droite : mode + difficulté + durée (empilés) ---
            Column {
                spacing: 16

            Column {
                spacing: 6
                Text { text: i18n.t("mode_header").replace(/\s*\(.*\)\s*/, ""); color: "#9fb3c8"; font.pixelSize: 15 }
                Repeater {
                    model: root.modeNames
                    Rectangle {
                        width: 300; height: 38; radius: 8
                        color: index === root.selectedMode ? "#e03131" : "#22304a"
                        border.color: "white"; border.width: index === root.selectedMode ? 2 : 0
                        Text { anchors.centerIn: parent; color: "white"; font.pixelSize: 16; text: modelData }
                        MouseArea {
                            anchors.fill: parent
                            onClicked: root.chooseMode(index)
                            onDoubleClicked: { root.chooseMode(index); root.start(); }
                        }
                    }
                }
            }

            // --- Colonne 3 : difficulté + durée ---
            Column {
                spacing: 6
                Text { text: i18n.t("diff_header").replace(/\s*\(.*\)\s*/, ""); color: "#9fb3c8"; font.pixelSize: 15 }
                Row {
                    spacing: 8
                    Repeater {
                        model: root.diffNames
                        Rectangle {
                            width: 110; height: 36; radius: 8
                            color: index === root.selectedDifficulty ? "#1c7ed6" : "#22304a"
                            border.color: "white"; border.width: index === root.selectedDifficulty ? 2 : 0
                            Text { anchors.centerIn: parent; color: "white"; font.pixelSize: 16; text: modelData }
                            MouseArea { anchors.fill: parent; onClicked: root.chooseDifficulty(index) }
                        }
                    }
                }
                Item { width: 1; height: 4 }
                Text { text: i18n.t("duration_header"); color: "#9fb3c8"; font.pixelSize: 15 }
                Row {
                    spacing: 8
                    Repeater {
                        model: [2, 5, 10, 15]
                        Rectangle {
                            width: 78; height: 36; radius: 8
                            readonly property int minutes: modelData
                            color: (keys.revision, keys.matchMinutes === minutes) ? "#1c7ed6" : "#22304a"
                            border.color: "white"
                            border.width: (keys.revision, keys.matchMinutes === minutes) ? 2 : 0
                            Text { anchors.centerIn: parent; color: "white"; font.pixelSize: 16; text: minutes + " " + i18n.t("min") }
                            MouseArea { anchors.fill: parent; onClicked: keys.setMatchMinutes(minutes) }
                        }
                    }
                }
            }
            }
        }

        Item { width: 1; height: 10 }

        // === Boutons d'action sur une seule ligne ===
        Row {
            anchors.horizontalCenter: parent.horizontalCenter
            spacing: 14
            Btn {
                width: 190
                visible: game.matchActive
                label: i18n.t("btn_resume"); bg: "#1c7ed6"
                onClicked: game.resumeMatch()
            }
            Btn { width: 190; label: i18n.t("btn_start"); bg: "#2f9e44"; onClicked: root.start() }
            Btn { width: 190; label: i18n.t("btn_keys"); onClicked: root.page = "keys" }
            Btn { width: 190; label: i18n.t("btn_quit"); bg: "#7a3030"; onClicked: Qt.quit() }
        }
    }

    // ======================= PAGE TOUCHES =======================
    Column {
        id: keysCol
        visible: root.page === "keys"
        anchors.centerIn: parent
        scale: root.keysScale
        spacing: 14

        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            text: i18n.t("keys_title"); color: "#ffd23f"; font.pixelSize: 34; font.bold: true
        }

        Row {
            anchors.horizontalCenter: parent.horizontalCenter
            spacing: 40

            // Colonne par joueur
            Repeater {
                model: [1, 2]
                Column {
                    property int player: modelData
                    spacing: 6
                    Text {
                        anchors.horizontalCenter: parent.horizontalCenter
                        text: player === 1 ? i18n.t("player1") : i18n.t("player2")
                        color: player === 1 ? "#ffd23f" : "#22d3ee"
                        font.pixelSize: 20; font.bold: true
                    }
                    Repeater {
                        model: root.actions
                        Row {
                            spacing: 10
                            property string action: modelData
                            Text {
                                width: 90
                                text: root.actionLabels[action]
                                color: "white"; font.pixelSize: 17
                                horizontalAlignment: Text.AlignRight
                                anchors.verticalCenter: parent.verticalCenter
                            }
                            Rectangle {
                                width: 150; height: 36; radius: 6
                                readonly property bool active:
                                    root.capturing && root.capturePlayer === player
                                    && root.captureAction === action
                                color: active ? "#e08a1c" : (kma.containsMouse ? "#33465f" : "#22304a")
                                border.color: "white"; border.width: active ? 2 : 1
                                Text {
                                    anchors.centerIn: parent
                                    color: "white"; font.pixelSize: 16
                                    // dépendance à keys.revision → rafraîchit après réaffectation
                                    text: parent.active
                                        ? i18n.t("press_key")
                                        : (keys.revision, keys.keyLabel(player, action))
                                }
                                MouseArea {
                                    id: kma
                                    anchors.fill: parent
                                    hoverEnabled: true
                                    onClicked: root.beginCapture(player, action)
                                }
                            }
                        }
                    }
                }
            }
        }

        Item { width: 1; height: 6 }

        Row {
            anchors.horizontalCenter: parent.horizontalCenter
            spacing: 16
            Btn { label: i18n.t("reset"); width: 200; onClicked: keys.resetDefaults() }
            Btn { label: i18n.t("back"); width: 200; bg: "#2f9e44"
                  onClicked: { root.cancelCapture(); root.page = "main"; } }
        }

        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            color: "#cbd5e1"; font.pixelSize: 14
            text: i18n.t("press_key")
            visible: root.capturing
        }
    }
}
