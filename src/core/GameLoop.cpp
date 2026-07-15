#include "core/GameLoop.h"

#include "core/GameWorld.h"
#include "bridge/SceneBridge.h"

#include <algorithm>

GameLoop::GameLoop(GameWorld *world, SceneBridge *bridge, QObject *parent)
    : QObject(parent), world_(world), bridge_(bridge)
{
    // ~125 Hz : on interroge souvent, mais la simulation avance par pas fixes.
    timer_.setInterval(8);
    connect(&timer_, &QTimer::timeout, this, &GameLoop::onTick);
}

void GameLoop::start()
{
    clock_.start();
    lastNs_ = clock_.nsecsElapsed();
    timer_.start();
}

void GameLoop::onTick()
{
    const qint64 now = clock_.nsecsElapsed();
    const double frame = static_cast<double>(now - lastNs_) / 1.0e9;
    lastNs_ = now;

    // Borne anti-spirale (si l'appli a été gelée / déboguée).
    accumulator_ += std::min(frame, 0.25);

    while (accumulator_ >= kFixedDt) {
        world_->fixedUpdate(kFixedDt);
        accumulator_ -= kFixedDt;
    }

    bridge_->sync(); // pousse le nouvel état vers QML
}
