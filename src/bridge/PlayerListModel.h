#pragma once

#include <QAbstractListModel>

class GameWorld;

// Expose la liste des joueurs à QML pour un Repeater3D.
// Les rôles fournissent position, orientation, couleur d'équipe et le flag
// "joueur contrôlé". refresh() est appelé à chaque tick de la boucle de jeu.
class PlayerListModel : public QAbstractListModel {
    Q_OBJECT
public:
    enum Roles {
        PosXRole = Qt::UserRole + 1,
        PosZRole,
        YawRole,
        TeamColorRole,
        ControlledByRole,   // 0 = IA, 1 = joueur 1, 2 = joueur 2
        SpeedRole,          // vitesse horizontale (m/s), pour l'animation
    };

    explicit PlayerListModel(GameWorld *world, QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    void refresh();

private:
    GameWorld *world_;
};
