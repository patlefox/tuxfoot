#pragma once

#include "model/Entity.h"

// Le ballon. Rayon ~0.22 m ; rebondit avec un coefficient de restitution.
struct Ball : Entity {
    Ball() {
        radius = 0.22f;
    }
    float restitution = 0.55f;
};
