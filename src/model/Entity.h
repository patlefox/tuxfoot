#pragma once

#include <QVector3D>

// Entité de base du monde : position, vitesse et orientation.
// Le terrain est dans le plan XZ, l'altitude sur Y. 1 unité = 1 mètre.
struct Entity {
    QVector3D position;         // mètres
    QVector3D velocity;         // mètres / seconde
    float yawDeg = 0.0f;        // orientation autour de Y, en degrés
    float radius = 0.5f;        // rayon de collision (cylindre), en mètres
};
