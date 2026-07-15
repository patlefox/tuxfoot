#pragma once

#include "model/Entity.h"

// Rôle d'un joueur sur le terrain.
enum class Role { Goalkeeper, Defender, Midfielder, Forward };

// Un joueur (Tux). team 0 = équipe A (attaque vers +X), team 1 = équipe B (-X).
struct Player : Entity {
    int team = 0;
    Role role = Role::Midfielder;
    QVector3D home;             // position de repos dans la formation

    float maxSpeed = 8.0f;       // m/s (course normale)
    float sprintSpeed = 13.0f;   // m/s (sprint)
    float accel = 34.0f;         // m/s^2 (réactivité des contrôles)
};
