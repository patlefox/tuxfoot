#include "bridge/PlayerListModel.h"

#include "core/GameWorld.h"

#include <QColor>

PlayerListModel::PlayerListModel(GameWorld *world, QObject *parent)
    : QAbstractListModel(parent), world_(world)
{
}

int PlayerListModel::rowCount(const QModelIndex &parent) const
{
    if (parent.isValid())
        return 0;
    return static_cast<int>(world_->players().size());
}

QVariant PlayerListModel::data(const QModelIndex &index, int role) const
{
    const auto &players = world_->players();
    const int row = index.row();
    if (row < 0 || row >= static_cast<int>(players.size()))
        return {};

    const Player &p = players[row];
    switch (role) {
    case PosXRole:
        return p.position.x();
    case PosZRole:
        return p.position.z();
    case YawRole:
        return p.yawDeg;
    case TeamColorRole:
        return (p.team == 0) ? QColor("#e03131") : QColor("#1c7ed6");
    case ControlledByRole:
        if (row == world_->controlledA())
            return 1;
        if (row == world_->controlledB())
            return 2;
        return 0;
    case SpeedRole:
        return QVector3D(p.velocity.x(), 0.0f, p.velocity.z()).length();
    default:
        return {};
    }
}

QHash<int, QByteArray> PlayerListModel::roleNames() const
{
    return {
        { PosXRole, "posX" },
        { PosZRole, "posZ" },
        { YawRole, "yaw" },
        { TeamColorRole, "teamColor" },
        { ControlledByRole, "controlledBy" },
        { SpeedRole, "speed" },
    };
}

void PlayerListModel::refresh()
{
    if (world_->players().empty())
        return;
    const QModelIndex first = index(0);
    const QModelIndex last = index(static_cast<int>(world_->players().size()) - 1);
    emit dataChanged(first, last,
                     { PosXRole, PosZRole, YawRole, TeamColorRole,
                       ControlledByRole, SpeedRole });
}
