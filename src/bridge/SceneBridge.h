#pragma once

#include <QObject>

#include "audio/SoundManager.h"

class GameWorld;
class PlayerListModel;

// Pont entre le moteur C++ et la scène QML.
class SceneBridge : public QObject {
    Q_OBJECT
    Q_PROPERTY(qreal ballX READ ballX NOTIFY changed)
    Q_PROPERTY(qreal ballY READ ballY NOTIFY changed)
    Q_PROPERTY(qreal ballZ READ ballZ NOTIFY changed)
    Q_PROPERTY(int scoreA READ scoreA NOTIFY changed)
    Q_PROPERTY(int scoreB READ scoreB NOTIFY changed)
    Q_PROPERTY(int mode READ mode NOTIFY changed)
    Q_PROPERTY(int difficulty READ difficulty NOTIFY changed)
    Q_PROPERTY(int phase READ phase NOTIFY changed)
    Q_PROPERTY(bool matchActive READ matchActive NOTIFY changed)
    Q_PROPERTY(int half READ half NOTIFY changed)
    Q_PROPERTY(int timeLeft READ timeLeft NOTIFY changed)
    Q_PROPERTY(qreal shotCharge READ shotCharge NOTIFY changed)
    Q_PROPERTY(qreal camX READ camX NOTIFY changed)
    Q_PROPERTY(qreal camY READ camY NOTIFY changed)
    Q_PROPERTY(qreal camZ READ camZ NOTIFY changed)
    Q_PROPERTY(qreal camPitch READ camPitch NOTIFY changed)
    Q_PROPERTY(QObject *players READ players CONSTANT)

public:
    explicit SceneBridge(GameWorld *world, QObject *parent = nullptr);

    qreal ballX() const;
    qreal ballY() const;
    qreal ballZ() const;
    int scoreA() const;
    int scoreB() const;
    int mode() const;
    int difficulty() const;
    int phase() const;
    bool matchActive() const;
    int half() const;
    int timeLeft() const;
    qreal shotCharge() const;
    qreal camX() const;
    qreal camY() const;
    qreal camZ() const;
    qreal camPitch() const;
    QObject *players() const;

    // Entrées et commandes appelées depuis QML.
    Q_INVOKABLE void setKey(int key, bool pressed);
    Q_INVOKABLE void startMatch(int mode, int halfSeconds, int difficulty);
    Q_INVOKABLE void togglePause();
    Q_INVOKABLE void continueGame();
    Q_INVOKABLE void returnToMenu();
    Q_INVOKABLE void resumeMatch();

    void sync();

signals:
    void changed();

private:
    GameWorld *world_;
    PlayerListModel *model_;
    SoundManager sound_;
};
