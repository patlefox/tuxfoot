#include "input/InputManager.h"

#include <QtCore/qnamespace.h>

InputManager::InputManager()
{
    // Mappings par défaut (surchargés ensuite par KeyConfig depuis le JSON).
    p1_ = { Qt::Key_Z, Qt::Key_S, Qt::Key_Q, Qt::Key_D, Qt::Key_Shift, Qt::Key_Space };
    p2_ = { Qt::Key_Up, Qt::Key_Down, Qt::Key_Left, Qt::Key_Right,
            Qt::Key_Control, Qt::Key_Return, Qt::Key_Enter };
}

void InputManager::setMapping(int slot, const KeyMapping &m)
{
    if (slot == 2)
        p2_ = m;
    else
        p1_ = m;
}

void InputManager::setKey(int key, bool pressed)
{
    if (pressed)
        keys_.insert(key);
    else
        keys_.remove(key);
}

void InputManager::clear()
{
    keys_.clear();
}

PlayerIntent InputManager::intentFor(const KeyMapping &m) const
{
    PlayerIntent intent;
    QVector3D dir;

    // Repère caméra : "haut" à l'écran = -Z, "droite" = +X.
    if (isDown(m.up))    dir.setZ(dir.z() - 1.0f);
    if (isDown(m.down))  dir.setZ(dir.z() + 1.0f);
    if (isDown(m.left))  dir.setX(dir.x() - 1.0f);
    if (isDown(m.right)) dir.setX(dir.x() + 1.0f);

    if (!dir.isNull())
        dir.normalize();
    intent.moveDir = dir;

    intent.sprint = isDown(m.sprint);
    intent.kick = isDown(m.kick) || (m.kickAlt >= 0 && isDown(m.kickAlt));
    return intent;
}

PlayerIntent InputManager::intentForPlayer(int slot) const
{
    return intentFor(slot == 2 ? p2_ : p1_);
}
