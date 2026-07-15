#pragma once

#include <QVector3D>

// Action décidée pour un joueur à un instant donné, qu'il soit humain ou IA.
// Sépare l'intention (décision) de son application (mouvement + physique).
struct PlayerAction {
    QVector3D moveDir;      // direction de déplacement voulue (XZ, normalisée ou nulle)
    bool sprint = false;
    float speedScale = 1.0f; // multiplicateur de vitesse (ex. porteur du ballon)

    bool kick = false;      // frappe le ballon ce tick (si en possession)
    QVector3D kickDir;      // direction de frappe (XZ)
    float kickPower = 0.0f; // m/s
    float kickLoft = 0.0f;  // composante verticale, m/s
};
