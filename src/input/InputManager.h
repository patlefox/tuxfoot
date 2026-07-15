#pragma once

#include <QSet>
#include <QVector3D>

// Intention de déplacement issue du clavier, indépendante du framerate.
struct PlayerIntent {
    QVector3D moveDir;      // direction voulue sur le plan XZ (normalisée ou nulle)
    bool sprint = false;
    bool kick = false;      // frappe / tir
};

// Mapping clavier d'un joueur.
struct KeyMapping {
    int up, down, left, right;
    int sprint;
    int kick;
    int kickAlt = -1;       // touche de frappe secondaire (optionnelle)
};

// Maintient l'état des touches enfoncées et le convertit en intention.
// Deux mappings : slot 1 (ZQSD) et slot 2 (flèches).
class InputManager {
public:
    InputManager();

    void setKey(int key, bool pressed);
    void clear();

    // Reconfigure le mapping d'un joueur (slot 1 ou 2).
    void setMapping(int slot, const KeyMapping &m);

    // slot = 1 (joueur 1) ou 2 (joueur 2).
    PlayerIntent intentForPlayer(int slot) const;

private:
    bool isDown(int key) const { return keys_.contains(key); }
    PlayerIntent intentFor(const KeyMapping &m) const;

    QSet<int> keys_;
    KeyMapping p1_;
    KeyMapping p2_;
};
