#include "core/GameWorld.h"

#include <QtMath>
#include <algorithm>
#include <cmath>
#include <limits>

namespace {
QVector3D flat(const QVector3D &v) { return QVector3D(v.x(), 0.0f, v.z()); }
}

GameWorld::GameWorld()
{
    setupTeams();
    resetKickoff();
}

// ---------------------------------------------------------------------------
// Commandes de la boucle de jeu
// ---------------------------------------------------------------------------

void GameWorld::startMatch(MatchMode mode, float halfSeconds, Difficulty difficulty)
{
    mode_ = mode;
    difficulty_ = difficulty;
    ai_.setDifficulty(difficulty);
    halfDuration_ = std::max(10.0f, halfSeconds);
    scoreA_ = 0;
    scoreB_ = 0;
    half_ = 1;
    matchClock_ = 0.0f;
    dir0_ = 1;                       // l'équipe A attaque vers +X en 1re mi-temps
    ai_.setAttackDir0(dir0_);
    setupTeams();                    // formation fraîche (camps par défaut)
    // Tirage au sort de l'équipe qui engage.
    initialKicker_ = std::uniform_int_distribution<int>(0, 1)(rng_);
    kickoffTeam_ = initialKicker_;
    resetKickoff();
    phase_ = Phase::Kickoff;
    phaseTimer_ = kKickoffDelay;
    matchActive_ = true;
}

void GameWorld::swapSides()
{
    // Les équipes changent de camp : on miroite les positions/formations en X
    // et on inverse le sens d'attaque.
    dir0_ = -dir0_;
    ai_.setAttackDir0(dir0_);
    for (Player &p : players_) {
        p.home.setX(-p.home.x());
        p.position.setX(-p.position.x());
    }
}

void GameWorld::togglePause()
{
    if (phase_ == Phase::Playing)
        phase_ = Phase::Paused;
    else if (phase_ == Phase::Paused)
        phase_ = Phase::Playing;
}

void GameWorld::continueGame()
{
    if (phase_ == Phase::HalfTime) {
        resetKickoff();
        phase_ = Phase::Kickoff;
        phaseTimer_ = kKickoffDelay;
    } else if (phase_ == Phase::FullTime) {
        returnToMenu();
    }
}

void GameWorld::returnToMenu()
{
    // On ouvre le menu SANS abandonner la partie : on mémorise la phase en
    // cours pour pouvoir la reprendre, et on ne réinitialise rien.
    if (matchActive_) {
        switch (phase_) {
        case Phase::Playing:
        case Phase::Paused:
        case Phase::Kickoff:
        case Phase::Goal:
        case Phase::HalfTime:
            resumePhase_ = phase_;
            break;
        default:
            resumePhase_ = Phase::Paused;
            break;
        }
    }
    phase_ = Phase::Menu;
}

void GameWorld::resumeMatch()
{
    if (!matchActive_ || phase_ != Phase::Menu)
        return;
    phase_ = (resumePhase_ == Phase::Menu) ? Phase::Paused : resumePhase_;
}

FrameEvents GameWorld::consumeEvents()
{
    const FrameEvents e = events_;
    events_ = FrameEvents{};
    return e;
}

int GameWorld::timeLeftSeconds() const
{
    const float left = halfDuration_ - matchClock_;
    return std::max(0, static_cast<int>(std::ceil(left)));
}

// ---------------------------------------------------------------------------
// Boucle principale : aiguille selon la phase
// ---------------------------------------------------------------------------

void GameWorld::fixedUpdate(double dt)
{
    switch (phase_) {
    case Phase::Menu:
    case Phase::Paused:
    case Phase::FullTime:
        updateCamera(dt);
        return;

    case Phase::HalfTime:
        phaseTimer_ -= static_cast<float>(dt);
        if (phaseTimer_ <= 0.0f) {
            resetKickoff();
            phase_ = Phase::Kickoff;
            phaseTimer_ = kKickoffDelay;
        }
        updateCamera(dt);
        return;

    case Phase::Goal:
        phaseTimer_ -= static_cast<float>(dt);
        if (phaseTimer_ <= 0.0f) {
            resetKickoff();
            phase_ = Phase::Kickoff;
            phaseTimer_ = kKickoffDelay;
        }
        updateCamera(dt);
        return;

    case Phase::Kickoff:
        phaseTimer_ -= static_cast<float>(dt);
        if (phaseTimer_ <= 0.0f) {
            phase_ = Phase::Playing;
            events_.whistle = true; // coup de sifflet de reprise
        }
        updateCamera(dt);
        return;

    case Phase::Playing:
        simulate(dt);
        if (phase_ == Phase::Playing) { // pas de but ce tick
            matchClock_ += static_cast<float>(dt);
            if (matchClock_ >= halfDuration_) {
                if (half_ == 1) {
                    half_ = 2;
                    matchClock_ = 0.0f;
                    swapSides();          // les équipes changent de camp
                    kickoffTeam_ = 1 - initialKicker_; // l'autre équipe engage
                    resetKickoff();
                    phase_ = Phase::HalfTime;
                    phaseTimer_ = kHalfTimePause;
                    events_.whistle = true;
                } else {
                    phase_ = Phase::FullTime;
                    matchActive_ = false;   // match terminé : plus reprenable
                    events_.whistle = true;
                }
            }
        }
        return;
    }
}

void GameWorld::simulate(double dt)
{
    selectControlled();

    std::vector<PlayerAction> acts(players_.size());
    for (int i = 0; i < static_cast<int>(players_.size()); ++i) {
        if (i == controlledA_)
            acts[i] = humanAction(1, i, dt);
        else if (i == controlledB_)
            acts[i] = humanAction(2, i, dt);
        else
            acts[i] = ai_.compute(players_, ball_, i);
    }

    for (int i = 0; i < static_cast<int>(players_.size()); ++i)
        applyMovement(players_[i], acts[i], dt);
    separatePlayers();

    resolvePossession(acts, dt);
    updateBall(dt);
    checkStuckBall(dt);
    checkGoals();
    updateCamera(dt);
}

void GameWorld::checkStuckBall(double dt)
{
    const QVector3D bxz = flat(ball_.position);
    int near = 0;
    QVector3D centroid(0.0f, 0.0f, 0.0f);
    for (const Player &p : players_) {
        if ((flat(p.position) - bxz).length() < 2.2f) {
            ++near;
            centroid += flat(p.position);
        }
    }

    const float speed = flat(ball_.velocity).length();
    if (speed < 1.5f && near >= 2) {
        ballStuckTimer_ += static_cast<float>(dt);
    } else {
        ballStuckTimer_ = 0.0f;
        return;
    }

    // Après 3 s de mêlée, on dégage le ballon vers un espace libre.
    if (ballStuckTimer_ > 3.0f) {
        centroid /= static_cast<float>(near);
        QVector3D away = bxz - centroid;
        away.setY(0.0f);
        if (away.length() < 0.1f)
            away = QVector3D(0.0f, 0.0f, stuckToggle_ ? 1.0f : -1.0f);
        away.normalize();
        ball_.velocity = away * 11.0f + QVector3D(0.0f, 3.5f, 0.0f);
        ballKickCd_ = 0.5f;
        ballStuckTimer_ = 0.0f;
        stuckToggle_ = !stuckToggle_;
        events_.kick = true;
    }
}

// ---------------------------------------------------------------------------
// Setup / sélection
// ---------------------------------------------------------------------------

void GameWorld::setupTeams()
{
    // Formation 4-4-2 : 1 gardien, 4 défenseurs, 4 milieux, 2 attaquants.
    // Coordonnées pour l'équipe A (attaque vers +X) ; l'équipe B est le miroir.
    struct Slot { Role role; float x, z; };
    const Slot base[11] = {
        { Role::Goalkeeper, -49.0f,   0.0f },
        { Role::Defender,   -38.0f, -24.0f },
        { Role::Defender,   -38.0f,  -8.0f },
        { Role::Defender,   -38.0f,   8.0f },
        { Role::Defender,   -38.0f,  24.0f },
        { Role::Midfielder, -18.0f, -24.0f },
        { Role::Midfielder, -18.0f,  -8.0f },
        { Role::Midfielder, -18.0f,   8.0f },
        { Role::Midfielder, -18.0f,  24.0f },
        { Role::Forward,      4.0f, -12.0f },
        { Role::Forward,      4.0f,  12.0f },
    };

    players_.clear();
    for (int team = 0; team < 2; ++team) {
        const float sign = (team == 0) ? 1.0f : -1.0f;
        for (const Slot &s : base) {
            Player p;
            p.team = team;
            p.role = s.role;
            p.radius = 0.5f;
            p.home = QVector3D(sign * s.x, 0.0f, s.z);
            p.position = p.home;
            players_.push_back(p);
        }
    }
    kickCd_.assign(players_.size(), 0.0f);
}

int GameWorld::nearestOutfield(int team, int exclude) const
{
    int best = -1;
    float bestDist = std::numeric_limits<float>::max();
    for (int i = 0; i < static_cast<int>(players_.size()); ++i) {
        if (i == exclude)
            continue;
        const Player &p = players_[i];
        if (p.team != team || p.role == Role::Goalkeeper)
            continue;
        const float d = (flat(ball_.position) - flat(p.position)).length();
        if (d < bestDist) {
            bestDist = d;
            best = i;
        }
    }
    return best;
}

void GameWorld::selectControlled()
{
    controlledA_ = nearestOutfield(0);
    switch (mode_) {
    case MatchMode::OnePlayer:
        controlledB_ = -1;
        break;
    case MatchMode::TwoCoop:
        controlledB_ = nearestOutfield(0, controlledA_);
        break;
    case MatchMode::TwoVersus:
        controlledB_ = nearestOutfield(1);
        break;
    }
}

PlayerAction GameWorld::humanAction(int slot, int playerIndex, double dt)
{
    PlayerAction a;
    const PlayerIntent it = input_.intentForPlayer(slot);
    a.moveDir = it.moveDir;
    a.sprint = it.sprint;

    // Le porteur du ballon court un peu plus vite (conduite dynamique).
    const Player &pl = players_[playerIndex];
    const float toBall = (QVector3D(ball_.position.x() - pl.position.x(), 0.0f,
                                    ball_.position.z() - pl.position.z())).length();
    if (toBall < pl.radius + ball_.radius + kControlRange)
        a.speedScale = 1.18f;

    // Frappe dosée : la puissance dépend de la durée d'appui sur la touche.
    // On charge tant que la touche est tenue, on tire au relâchement.
    const int s = (slot == 2) ? 1 : 0;
    if (it.kick) {
        chargeTime_[s] = std::min(kMaxCharge, chargeTime_[s] + static_cast<float>(dt));
    } else {
        if (chargeTime_[s] > 0.001f) {
            const float frac = std::clamp(chargeTime_[s] / kMaxCharge, 0.0f, 1.0f);
            const float yaw = qDegreesToRadians(pl.yawDeg);
            a.kick = true;
            a.kickDir = QVector3D(std::sin(yaw), 0.0f, std::cos(yaw));
            a.kickPower = kKickMin + (kKickMax - kKickMin) * frac;
            a.kickLoft = kKickLoft * (0.6f + 0.8f * frac);
        }
        chargeTime_[s] = 0.0f;
    }
    return a;
}

float GameWorld::shotChargeFraction() const
{
    return std::min(1.0f, std::max(chargeTime_[0], chargeTime_[1]) / kMaxCharge);
}

// ---------------------------------------------------------------------------
// Physique / mouvement
// ---------------------------------------------------------------------------

void GameWorld::applyMovement(Player &p, const PlayerAction &a, double dt)
{
    const float speed = (a.sprint ? p.sprintSpeed : p.maxSpeed) * a.speedScale;
    const QVector3D targetVel = a.moveDir * speed;

    QVector3D dv = targetVel - p.velocity;
    const float maxDelta = p.accel * static_cast<float>(dt);
    if (dv.length() > maxDelta && !dv.isNull())
        dv = dv.normalized() * maxDelta;
    p.velocity += dv;

    p.position += p.velocity * static_cast<float>(dt);

    if (p.velocity.length() > 0.1f)
        p.yawDeg = qRadiansToDegrees(std::atan2(p.velocity.x(), p.velocity.z()));

    clampToPitch(p);
}

void GameWorld::separatePlayers()
{
    for (int i = 0; i < static_cast<int>(players_.size()); ++i) {
        for (int j = i + 1; j < static_cast<int>(players_.size()); ++j) {
            QVector3D d = flat(players_[i].position) - flat(players_[j].position);
            const float minDist = players_[i].radius + players_[j].radius;
            const float dist = d.length();
            if (dist > 0.0001f && dist < minDist) {
                const QVector3D push = d.normalized() * (minDist - dist) * 0.5f;
                players_[i].position += push;
                players_[j].position -= push;
            }
        }
    }
    for (Player &p : players_)
        clampToPitch(p);
}

void GameWorld::resolvePossession(const std::vector<PlayerAction> &acts, double dt)
{
    for (float &cd : kickCd_)
        cd = std::max(0.0f, cd - static_cast<float>(dt));
    ballKickCd_ = std::max(0.0f, ballKickCd_ - static_cast<float>(dt));

    int best = -1;
    float bestDist = std::numeric_limits<float>::max();
    for (int i = 0; i < static_cast<int>(players_.size()); ++i) {
        const float d = (flat(ball_.position) - flat(players_[i].position)).length();
        const float range = players_[i].radius + ball_.radius + kControlRange;
        if (d < range && d < bestDist) {
            bestDist = d;
            best = i;
        }
    }
    if (best < 0)
        return;

    Player &p = players_[best];
    const PlayerAction &a = acts[best];
    const float yaw = qDegreesToRadians(p.yawDeg);
    QVector3D facing(std::sin(yaw), 0.0f, std::cos(yaw));

    // Frappe : soumise à un cooldown par joueur ET à un délai global sur le
    // ballon, pour ne pas le renvoyer en rafale quand des joueurs s'amassent.
    if (a.kick && kickCd_[best] <= 0.0f && ballKickCd_ <= 0.0f) {
        QVector3D dir = a.kickDir;
        dir.setY(0.0f);
        if (dir.isNull())
            dir = facing;
        dir.normalize();
        ball_.velocity = dir * a.kickPower + QVector3D(0.0f, a.kickLoft, 0.0f);
        kickCd_[best] = 0.35f;
        ballKickCd_ = 0.26f;      // aucune reprise immédiate par un autre joueur
        events_.kick = true;
    } else if (bestDist < p.radius + ball_.radius + 0.05f) {
        // Dribble : on ne conduit le ballon que si le joueur avance vraiment.
        // Sinon on laisse la physique agir (évite le ballon qui "saute" quand
        // des joueurs immobiles s'amassent autour).
        const QVector3D pv(p.velocity.x(), 0.0f, p.velocity.z());
        if (pv.length() > 1.0f) {
            ball_.position = p.position + facing * (p.radius + ball_.radius + 0.02f);
            ball_.position.setY(ball_.radius);
            ball_.velocity = pv;
        }
    }
}

void GameWorld::updateBall(double dt)
{
    const float fdt = static_cast<float>(dt);
    const bool onGround = ball_.position.y() <= ball_.radius + 0.001f;

    ball_.velocity.setY(ball_.velocity.y() - kGravity * fdt);

    if (onGround) {
        const float damp = std::pow(kGroundDamp, fdt);
        ball_.velocity.setX(ball_.velocity.x() * damp);
        ball_.velocity.setZ(ball_.velocity.z() * damp);
    }

    ball_.position += ball_.velocity * fdt;

    if (ball_.position.y() < ball_.radius) {
        ball_.position.setY(ball_.radius);
        if (ball_.velocity.y() < 0.0f)
            ball_.velocity.setY(-ball_.velocity.y() * ball_.restitution);
        if (std::abs(ball_.velocity.y()) < 0.5f)
            ball_.velocity.setY(0.0f);
    }

    const bool inGoalMouth =
        std::abs(ball_.position.z()) < kGoalHalfWidth &&
        ball_.position.y() < kGoalHeight;

    if (ball_.position.z() > kHalfWidth) {
        ball_.position.setZ(kHalfWidth);
        ball_.velocity.setZ(-ball_.velocity.z() * ball_.restitution);
    } else if (ball_.position.z() < -kHalfWidth) {
        ball_.position.setZ(-kHalfWidth);
        ball_.velocity.setZ(-ball_.velocity.z() * ball_.restitution);
    }

    if (!inGoalMouth) {
        if (ball_.position.x() > kHalfLength) {
            ball_.position.setX(kHalfLength);
            ball_.velocity.setX(-ball_.velocity.x() * ball_.restitution);
        } else if (ball_.position.x() < -kHalfLength) {
            ball_.position.setX(-kHalfLength);
            ball_.velocity.setX(-ball_.velocity.x() * ball_.restitution);
        }
    }
}

void GameWorld::updateCamera(double dt)
{
    const float fdt = static_cast<float>(dt);

    // Point focal "télé" : on suit surtout le ballon, avec une anticipation
    // dans le sens de son déplacement (travelling), plus une légère prise en
    // compte du joueur contrôlé pour le garder dans le cadre.
    QVector3D ballF = flat(ball_.position);
    QVector3D lead = flat(ball_.velocity) * 0.35f;
    if (lead.length() > 12.0f)              // borne l'anticipation
        lead = lead.normalized() * 12.0f;

    QVector3D rawFocus = ballF + lead;
    if (controlledA_ >= 0)
        rawFocus = rawFocus * 0.85f + flat(players_[controlledA_].position) * 0.15f;

    // Amplitude de l'action = écartement du ballon et des joueurs contrôlés.
    float extent = 0.0f;
    auto consider = [&](const QVector3D &pos) {
        extent = std::max(extent, (flat(pos) - rawFocus).length());
    };
    consider(ball_.position);
    if (controlledA_ >= 0) consider(players_[controlledA_].position);
    if (controlledB_ >= 0) consider(players_[controlledB_].position);

    // 1er lissage : le point focal et l'amplitude (fort amortissement).
    const float fa = std::clamp(2.5f * fdt, 0.0f, 1.0f);
    const float ea = std::clamp(1.2f * fdt, 0.0f, 1.0f);
    focusX_  += (rawFocus.x() - focusX_) * fa;
    focusZ_  += (rawFocus.z() - focusZ_) * fa;
    extentS_ += (extent - extentS_) * ea;

    // Vue rapprochée type télédiffusion, qui dézoome un peu si l'action s'étale.
    const float height = std::clamp(30.0f + 0.55f * extentS_, 30.0f, 75.0f);
    const float back   = std::clamp(46.0f + 0.75f * extentS_, 46.0f, 105.0f);
    const float pitch  = -qRadiansToDegrees(std::atan2(height, back));

    const float tX = std::clamp(focusX_, -32.0f, 32.0f);
    const float tY = height;
    const float tZ = focusZ_ + back;

    // 2e lissage : la caméra rejoint doucement sa cible (travelling fluide).
    const float a = std::clamp(4.0f * fdt, 0.0f, 1.0f);
    camX_     += (tX - camX_) * a;
    camY_     += (tY - camY_) * a;
    camZ_     += (tZ - camZ_) * a;
    camPitch_ += (pitch - camPitch_) * a;
}

void GameWorld::checkGoals()
{
    const bool inGoalMouth =
        std::abs(ball_.position.z()) < kGoalHalfWidth &&
        ball_.position.y() < kGoalHeight;
    if (!inGoalMouth)
        return;

    bool scored = false;
    if (ball_.position.x() < -kHalfLength) {
        // Filet gauche : marque l'équipe qui attaque vers -X.
        if (dir0_ > 0) { ++scoreB_; kickoffTeam_ = 0; }  // B marque → A encaisse et engage
        else           { ++scoreA_; kickoffTeam_ = 1; }
        scored = true;
    } else if (ball_.position.x() > kHalfLength) {
        // Filet droit : marque l'équipe qui attaque vers +X.
        if (dir0_ > 0) { ++scoreA_; kickoffTeam_ = 1; }  // A marque → B encaisse et engage
        else           { ++scoreB_; kickoffTeam_ = 0; }
        scored = true;
    }

    if (scored) {
        events_.goal = true;
        events_.whistle = true;
        // On laisse le ballon et les joueurs en place pour la célébration ;
        // resetKickoff() est appelé à la fin de la phase Goal.
        phase_ = Phase::Goal;
        phaseTimer_ = kGoalCelebration;
    }
}

void GameWorld::resetKickoff()
{
    ball_.position = QVector3D(0.0f, ball_.radius, 0.0f);
    ball_.velocity = QVector3D(0.0f, 0.0f, 0.0f);
    for (Player &p : players_) {
        p.position = p.home;
        p.velocity = QVector3D(0.0f, 0.0f, 0.0f);
    }
    std::fill(kickCd_.begin(), kickCd_.end(), 0.3f);
    ballKickCd_ = 0.0f;
    ballStuckTimer_ = 0.0f;

    const float ad = attackDirTeam(kickoffTeam_);

    // 1) Sortir les adversaires du rond central (rayon 9,15 m).
    for (Player &p : players_) {
        if (p.team == kickoffTeam_)
            continue;
        QVector3D d = flat(p.position);
        if (d.length() < 9.6f) {
            if (d.length() < 0.1f)
                d = QVector3D(-ad, 0.0f, 0.0f); // vers leur camp
            p.position = d.normalized() * 9.6f;
        }
    }

    // 2) Placer un attaquant de l'équipe qui engage sur le ballon.
    int taker = -1;
    float bestDist = std::numeric_limits<float>::max();
    for (int i = 0; i < static_cast<int>(players_.size()); ++i) {
        const Player &p = players_[i];
        if (p.team != kickoffTeam_ || p.role != Role::Forward)
            continue;
        const float d = flat(p.home).length();
        if (d < bestDist) { bestDist = d; taker = i; }
    }
    if (taker < 0)
        taker = nearestOutfield(kickoffTeam_); // repli

    if (taker >= 0) {
        Player &t = players_[taker];
        // Juste derrière le ballon, côté de son propre camp, face au but adverse.
        t.position = QVector3D(-ad * (t.radius + ball_.radius + 0.03f), 0.0f, 0.0f);
        t.velocity = QVector3D(0.0f, 0.0f, 0.0f);
        t.yawDeg = (ad > 0.0f) ? 90.0f : -90.0f;
    }
}

void GameWorld::clampToPitch(Player &p) const
{
    p.position.setX(std::clamp(p.position.x(), -kHalfLength, kHalfLength));
    p.position.setZ(std::clamp(p.position.z(), -kHalfWidth, kHalfWidth));
    p.position.setY(0.0f);
}
