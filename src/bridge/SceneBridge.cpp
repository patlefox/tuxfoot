#include "bridge/SceneBridge.h"

#include "core/GameWorld.h"
#include "bridge/PlayerListModel.h"

SceneBridge::SceneBridge(GameWorld *world, QObject *parent)
    : QObject(parent), world_(world), model_(new PlayerListModel(world, this))
{
}

qreal SceneBridge::ballX() const { return world_->ball().position.x(); }
qreal SceneBridge::ballY() const { return world_->ball().position.y(); }
qreal SceneBridge::ballZ() const { return world_->ball().position.z(); }

int SceneBridge::scoreA() const { return world_->scoreA(); }
int SceneBridge::scoreB() const { return world_->scoreB(); }
int SceneBridge::mode() const { return static_cast<int>(world_->mode()); }
int SceneBridge::difficulty() const { return static_cast<int>(world_->difficulty()); }
int SceneBridge::phase() const { return static_cast<int>(world_->phase()); }
bool SceneBridge::matchActive() const { return world_->matchActive(); }
int SceneBridge::half() const { return world_->half(); }
int SceneBridge::timeLeft() const { return world_->timeLeftSeconds(); }
qreal SceneBridge::shotCharge() const { return world_->shotChargeFraction(); }

qreal SceneBridge::camX() const { return world_->camX(); }
qreal SceneBridge::camY() const { return world_->camY(); }
qreal SceneBridge::camZ() const { return world_->camZ(); }
qreal SceneBridge::camPitch() const { return world_->camPitch(); }

QObject *SceneBridge::players() const { return model_; }

void SceneBridge::setKey(int key, bool pressed)
{
    world_->input().setKey(key, pressed);
}

void SceneBridge::startMatch(int mode, int halfSeconds, int difficulty)
{
    world_->startMatch(static_cast<MatchMode>(mode),
                       static_cast<float>(halfSeconds),
                       static_cast<Difficulty>(difficulty));
}

void SceneBridge::togglePause() { world_->togglePause(); }
void SceneBridge::continueGame() { world_->continueGame(); }
void SceneBridge::returnToMenu() { world_->returnToMenu(); }
void SceneBridge::resumeMatch() { world_->resumeMatch(); }

void SceneBridge::sync()
{
    model_->refresh();

    // Ambiance de foule : active dès qu'un match est en cours (hors menu).
    sound_.setCrowd(world_->phase() != Phase::Menu);

    // Événements du moteur → effets sonores.
    const FrameEvents e = world_->consumeEvents();
    if (e.whistle) sound_.playWhistle();
    if (e.goal)  { sound_.playGoal(); sound_.playCheer(); } // but + cri de joie
    if (e.kick)    sound_.playKick();

    emit changed();
}
