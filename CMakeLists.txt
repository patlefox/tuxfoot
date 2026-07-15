cmake_minimum_required(VERSION 3.21)

project(TuxFoot VERSION 0.10.2 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

# Qt 6 : modules nécessaires. Minimum 6.4 pour couvrir Ubuntu 24.04 LTS
# (Qt 6.4.2), la base de Linux Mint 22.x.
find_package(Qt6 6.4 REQUIRED COMPONENTS Quick Quick3D Multimedia)

# Note : pas de mot-clé REQUIRES ici (apparu en Qt 6.5) → compatible Qt 6.4.
qt_standard_project_setup()

# L'exécutable de l'application + les sources C++ du moteur.
qt_add_executable(tuxfoot
    src/main.cpp
    src/input/InputManager.cpp
    src/core/GameWorld.cpp
    src/core/GameLoop.cpp
    src/ai/AIController.cpp
    src/audio/SoundManager.cpp
    src/i18n/Localization.cpp
    src/config/KeyConfig.cpp
    src/bridge/SceneBridge.cpp
    src/bridge/PlayerListModel.cpp
)

# Permet des includes relatifs à src/ (ex. "core/GameWorld.h").
target_include_directories(tuxfoot PRIVATE src)

# Le module QML "TuxFoot" : il embarque les fichiers .qml dans le binaire.
qt_add_qml_module(tuxfoot
    URI TuxFoot
    VERSION 1.0
    # Préfixe figé pour un chemin qrc identique sur Qt 6.4 et 6.5+
    # (en 6.5 la politique QTP0001 le mettrait à /qt/qml, en 6.4 ce serait /).
    RESOURCE_PREFIX "/qt/qml"
    QML_FILES
        qml/Main.qml
        qml/PitchView3D.qml
        qml/PlayerNode.qml
        qml/GoalNode.qml
        qml/PitchMarkings.qml
        qml/StadiumNode.qml
        qml/MainMenu.qml
        qml/Hud.qml
    RESOURCES
        textures/crowd.png
        icons/tuxfoot.png
        icons/tux.png
        icons/ball.png
)

target_link_libraries(tuxfoot
    PRIVATE
        Qt6::Quick
        Qt6::Quick3D
        Qt6::Multimedia
)

# Copie le dossier des sons à côté de l'exécutable après chaque build
# (le jeu les charge depuis <exécutable>/sounds/).
add_custom_command(TARGET tuxfoot POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_CURRENT_SOURCE_DIR}/sounds
        $<TARGET_FILE_DIR:tuxfoot>/sounds
)

# ---------------------------------------------------------------------------
# Installation (make install / cmake --install) — utilisée par les paquets.
# ---------------------------------------------------------------------------
include(GNUInstallDirs)

install(TARGETS tuxfoot RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})

install(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/sounds/
        DESTINATION ${CMAKE_INSTALL_DATADIR}/tuxfoot/sounds)

install(FILES ${CMAKE_CURRENT_SOURCE_DIR}/packaging/tuxfoot.desktop
        DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)

install(FILES ${CMAKE_CURRENT_SOURCE_DIR}/icons/tuxfoot.png
        DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/512x512/apps)
install(FILES ${CMAKE_CURRENT_SOURCE_DIR}/icons/tuxfoot-256.png
        DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/256x256/apps RENAME tuxfoot.png)
install(FILES ${CMAKE_CURRENT_SOURCE_DIR}/icons/tuxfoot-128.png
        DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/128x128/apps RENAME tuxfoot.png)

install(FILES ${CMAKE_CURRENT_SOURCE_DIR}/LICENSE
        DESTINATION ${CMAKE_INSTALL_DATADIR}/licenses/tuxfoot)

# ---------------------------------------------------------------------------
# CPack : génération d'un paquet .deb (cpack -G DEB).
# ---------------------------------------------------------------------------
set(CPACK_PACKAGE_NAME "tuxfoot")
set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "TuxFoot — jeu de football 3D avec Tux")
set(CPACK_PACKAGE_CONTACT "Patrick Fox <patrick.fox@laposte.net>")

set(CPACK_DEBIAN_PACKAGE_MAINTAINER "Patrick Fox <patrick.fox@laposte.net>")
set(CPACK_DEBIAN_PACKAGE_SECTION "games")
set(CPACK_DEBIAN_PACKAGE_PRIORITY "optional")
# Nom de fichier à la convention Debian : tuxfoot_0.8.2_amd64.deb
set(CPACK_DEBIAN_FILE_NAME "DEB-DEFAULT")
# Détection automatique des dépendances de bibliothèques partagées.
set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS ON)
# Dépendances runtime, toutes vérifiées sur Ubuntu 24.04 « noble »
# (base de Linux Mint 22.x, Qt 6.4.2). SHLIBDEPS ajoute en plus les libs
# directement liées ; on déclare ici explicitement :
#  - les modules QML (non vus par shlibdeps) ; QtQuick3D = qml6-module-quick3d
#  - libqt6concurrent6t64 : tirée par le rendu Quick3D (sinon libQt6Concurrent.so.6 manque)
#  - libqt6multimedia6 : pour le son (QSoundEffect)
set(CPACK_DEBIAN_PACKAGE_DEPENDS
    "qml6-module-qtquick, qml6-module-qtquick-window, qml6-module-quick3d, qml6-module-qtqml-workerscript, qml6-module-qtqml-models, libqt6quick3dassetimport6, libqt6concurrent6t64, libqt6multimedia6, libpulse0, libproxy1v5")

include(CPack)
