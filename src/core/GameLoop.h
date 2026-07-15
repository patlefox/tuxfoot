#pragma once

#include <QObject>
#include <QTimer>
#include <QElapsedTimer>

class GameWorld;
class SceneBridge;

// Boucle de jeu à pas de temps fixe (60 Hz).
// Un QTimer cadence les mises à jour ; le temps réel écoulé est mesuré avec
// QElapsedTimer et accumulé pour rester indépendant du framerate.
class GameLoop : public QObject {
    Q_OBJECT
public:
    GameLoop(GameWorld *world, SceneBridge *bridge, QObject *parent = nullptr);

    void start();

private slots:
    void onTick();

private:
    GameWorld *world_;
    SceneBridge *bridge_;
    QTimer timer_;
    QElapsedTimer clock_;
    qint64 lastNs_ = 0;
    double accumulator_ = 0.0;

    static constexpr double kFixedDt = 1.0 / 60.0; // pas de simulation (s)
};
