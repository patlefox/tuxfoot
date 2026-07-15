#include "ai/AIController.h"

#include "core/GameWorld.h"

#include <QtMath>
#include <algorithm>
#include <cmath>
#include <limits>

namespace {

QVector3D dirTo(const QVector3D &from, const QVector3D &to)
{
    QVector3D d = to - from;
    d.setY(0.0f);
    if (d.isNull())
        return QVector3D();
    return d.normalized();
}

QVector3D flat(const QVector3D &v)
{
    return QVector3D(v.x(), 0.0f, v.z());
}

// Rotation d'un vecteur XZ autour de Y.
QVector3D rotateY(const QVector3D &v, float angleRad)
{
    const float c = std::cos(angleRad);
    const float s = std::sin(angleRad);
    return QVector3D(v.x() * c + v.z() * s, 0.0f, -v.x() * s + v.z() * c);
}

constexpr float kShootPowerBase = 18.0f;

} // namespace

AIController::AIController()
{
    setDifficulty(Difficulty::Normal);
}

void AIController::setDifficulty(Difficulty d)
{
    diff_ = d;
    switch (d) {
    case Difficulty::Easy:
        aimNoise_ = 0.22f; pressDist_ = 2.5f; shootRange_ = 18.0f; chaserSprints_ = false;
        break;
    case Difficulty::Normal:
        aimNoise_ = 0.10f; pressDist_ = 3.5f; shootRange_ = 24.0f; chaserSprints_ = true;
        break;
    case Difficulty::Hard:
        aimNoise_ = 0.04f; pressDist_ = 4.5f; shootRange_ = 28.0f; chaserSprints_ = true;
        break;
    }
}

QVector3D AIController::aimWithNoise(const QVector3D &dir)
{
    if (dir.isNull())
        return dir;
    std::uniform_real_distribution<float> dist(-aimNoise_, aimNoise_);
    return rotateY(dir, dist(rng_));
}

int AIController::teamChaser(const std::vector<Player> &players,
                             const Ball &ball, int team) const
{
    int best = -1;
    float bestDist = std::numeric_limits<float>::max();
    for (int i = 0; i < static_cast<int>(players.size()); ++i) {
        const Player &p = players[i];
        if (p.team != team || p.role == Role::Goalkeeper)
            continue;
        const float d = (flat(ball.position) - flat(p.position)).length();
        if (d < bestDist) {
            bestDist = d;
            best = i;
        }
    }
    return best;
}

int AIController::teamSupport(const std::vector<Player> &players,
                              const Ball &ball, int team, int exclude) const
{
    int best = -1;
    float bestDist = std::numeric_limits<float>::max();
    for (int i = 0; i < static_cast<int>(players.size()); ++i) {
        if (i == exclude)
            continue;
        const Player &p = players[i];
        if (p.team != team || p.role == Role::Goalkeeper)
            continue;
        const float d = (flat(ball.position) - flat(p.position)).length();
        if (d < bestDist) {
            bestDist = d;
            best = i;
        }
    }
    return best;
}

int AIController::possessingTeam(const std::vector<Player> &players, const Ball &ball) const
{
    const int c0 = teamChaser(players, ball, 0);
    const int c1 = teamChaser(players, ball, 1);
    const float d0 = (c0 >= 0)
        ? (flat(ball.position) - flat(players[c0].position)).length()
        : std::numeric_limits<float>::max();
    const float d1 = (c1 >= 0)
        ? (flat(ball.position) - flat(players[c1].position)).length()
        : std::numeric_limits<float>::max();
    return (d0 <= d1) ? 0 : 1;
}

int AIController::nearestOpponent(const std::vector<Player> &players,
                                 const QVector3D &pos, int team) const
{
    int best = -1;
    float bestDist = std::numeric_limits<float>::max();
    for (int i = 0; i < static_cast<int>(players.size()); ++i) {
        const Player &p = players[i];
        if (p.team == team || p.role == Role::Goalkeeper)
            continue;
        const float d = (flat(p.position) - flat(pos)).length();
        if (d < bestDist) {
            bestDist = d;
            best = i;
        }
    }
    return best;
}

int AIController::ballOwner(const std::vector<Player> &players, const Ball &ball) const
{
    int best = -1;
    float bestDist = std::numeric_limits<float>::max();
    for (int i = 0; i < static_cast<int>(players.size()); ++i) {
        const float d = (flat(ball.position) - flat(players[i].position)).length();
        const float range = players[i].radius + ball.radius + 0.4f;
        if (d < range && d < bestDist) { bestDist = d; best = i; }
    }
    return best;
}

int AIController::nearestDefenderTo(const std::vector<Player> &players, int target, int team) const
{
    const QVector3D tp = flat(players[target].position);
    int best = -1;
    float bestDist = std::numeric_limits<float>::max();
    for (int i = 0; i < static_cast<int>(players.size()); ++i) {
        if (players[i].team != team || players[i].role != Role::Defender)
            continue;
        const float d = (flat(players[i].position) - tp).length();
        if (d < bestDist) { bestDist = d; best = i; }
    }
    return best;
}

QVector3D AIController::offBallTarget(const std::vector<Player> &players, const Ball &ball,
                                     int index, bool attacking, bool isSupport) const
{
    const Player &p = players[index];
    const float attackDir = attackDirFor(p.team);
    const float ownGoalX = -attackDir * GameWorld::kHalfLength;

    // 1) Bloc équipe : monte en attaque, se replie en défense, selon le ballon.
    const float ballAdvance = attackDir * ball.position.x(); // + si ballon en zone offensive
    const float push = attacking
        ? std::clamp(12.0f + 0.5f * ballAdvance, 0.0f, 28.0f)
        : std::clamp(-12.0f + 0.4f * ballAdvance, -26.0f, 4.0f);
    // On conserve fortement le couloir (largeur d'équipe : les ailiers restent
    // larges, les axiaux restent dans l'axe) → vraie forme d'équipe.
    QVector3D target(p.home.x() + attackDir * push,
                     0.0f,
                     p.home.z() * 0.78f + ball.position.z() * 0.20f);

    const QVector3D pXZ = flat(p.position);

    // 2) Initiatives par rôle.
    if (!attacking && p.role == Role::Defender) {
        // Le porteur adverse menace-t-il dans notre tiers défensif ?
        const int owner = ballOwner(players, ball);
        const bool oppOwner = (owner >= 0 && players[owner].team != p.team);
        const bool inOwnThird = oppOwner && (attackDir * ball.position.x() < -12.0f);

        if (inOwnThird && nearestDefenderTo(players, owner, p.team) == index) {
            // Aller au contact : contester le porteur, côté but.
            const QVector3D o = flat(players[owner].position);
            const QVector3D toOwnGoal = dirTo(o, QVector3D(ownGoalX, 0.0f, 0.0f));
            target = o + toOwnGoal * 1.0f;
        } else {
            // Sinon, marquage individuel assigné (côté but sur son homme).
            const int opp = markAssignment(players, index);
            if (opp >= 0) {
                const QVector3D o = flat(players[opp].position);
                const QVector3D toOwnGoal = dirTo(o, QVector3D(ownGoalX, 0.0f, 0.0f));
                target = o + toOwnGoal * 2.5f;
            }
        }
    } else if (isSupport) {
        if (attacking) {
            // Soutien offensif : offrir une solution de passe, avancé et écarté.
            const QVector3D carrier = flat(ball.position);
            const float lateral = (p.home.z() >= 0.0f ? 1.0f : -1.0f) * 10.0f;
            target = QVector3D(carrier.x() + attackDir * 10.0f, 0.0f,
                               std::clamp(carrier.z() + lateral, -28.0f, 28.0f));
        } else {
            // 2e défenseur : couvrir l'espace entre le ballon et le but.
            const QVector3D b = flat(ball.position);
            const QVector3D toOwnGoal = dirTo(b, QVector3D(ownGoalX, 0.0f, 0.0f));
            target = b + toOwnGoal * 6.0f;
        }
    } else if (attacking && p.role == Role::Forward) {
        // Appel en profondeur vers le but adverse.
        target.setX(target.x() + attackDir * 8.0f);
    }

    // 3) Se démarquer : si je suis serré par un adversaire en phase offensive,
    // je décroche latéralement vers l'espace libre et je propose un appel.
    if (attacking) {
        const int marker = nearestOpponent(players, p.position, p.team);
        if (marker >= 0 && (flat(players[marker].position) - pXZ).length() < 2.8f) {
            const float side = (p.home.z() >= 0.0f) ? 1.0f : -1.0f;
            target.setZ(std::clamp(target.z() + side * 7.0f, -30.0f, 30.0f));
            target.setX(target.x() + attackDir * 3.0f);
        }
    }

    // Rester dans les limites du terrain.
    target.setX(std::clamp(target.x(), -GameWorld::kHalfLength + 2.0f, GameWorld::kHalfLength - 2.0f));
    target.setZ(std::clamp(target.z(), -GameWorld::kHalfWidth + 2.0f, GameWorld::kHalfWidth - 2.0f));
    return target;
}

bool AIController::underPressure(const std::vector<Player> &players, int index) const
{
    const Player &p = players[index];
    for (int i = 0; i < static_cast<int>(players.size()); ++i) {
        if (players[i].team == p.team)
            continue;
        if ((flat(players[i].position) - flat(p.position)).length() < pressDist_)
            return true;
    }
    return false;
}

bool AIController::laneBlocked(const std::vector<Player> &players, int team,
                              const QVector3D &from, const QVector3D &to) const
{
    const QVector3D a = flat(from);
    const QVector3D b = flat(to);
    const QVector3D ab = b - a;
    const float len2 = QVector3D::dotProduct(ab, ab);
    if (len2 < 0.01f)
        return false;
    for (int i = 0; i < static_cast<int>(players.size()); ++i) {
        if (players[i].team == team || players[i].role == Role::Goalkeeper)
            continue;
        const QVector3D o = flat(players[i].position);
        float t = QVector3D::dotProduct(o - a, ab) / len2;
        t = std::clamp(t, 0.0f, 1.0f);
        const QVector3D closest = a + ab * t;
        if ((o - closest).length() < 2.2f)  // adversaire sur la trajectoire
            return true;
    }
    return false;
}

int AIController::bestPassTarget(const std::vector<Player> &players, int passer) const
{
    const Player &p = players[passer];
    const float sign = attackDirFor(p.team);
    const float attackX = sign * GameWorld::kHalfLength;

    int best = -1;
    float bestScore = -std::numeric_limits<float>::max();
    for (int i = 0; i < static_cast<int>(players.size()); ++i) {
        if (i == passer)
            continue;
        const Player &m = players[i];
        if (m.team != p.team || m.role == Role::Goalkeeper)
            continue;

        const float dist = (flat(m.position) - flat(p.position)).length();
        if (dist < 4.0f || dist > 35.0f)
            continue;

        const float advance = sign * (m.position.x() - p.position.x());
        if (advance <= 1.0f)
            continue;

        // On ne passe que dans un couloir dégagé.
        if (laneBlocked(players, p.team, p.position, m.position))
            continue;

        const float goalGain = -sign * (attackX - m.position.x());
        const float score = advance + goalGain * 0.25f;
        if (score > bestScore) {
            bestScore = score;
            best = i;
        }
    }
    return best;
}

int AIController::markAssignment(const std::vector<Player> &players, int defender) const
{
    const Player &d = players[defender];
    const float attackDir = attackDirFor(d.team);

    int best = -1;
    float bestDanger = -std::numeric_limits<float>::max();
    for (int o = 0; o < static_cast<int>(players.size()); ++o) {
        const Player &opp = players[o];
        if (opp.team == d.team || opp.role == Role::Goalkeeper)
            continue;

        // Le défenseur "propriétaire" de cet adversaire = le plus proche
        // de la même équipe : évite que deux défenseurs marquent le même homme.
        int owner = -1;
        float ownerDist = std::numeric_limits<float>::max();
        for (int k = 0; k < static_cast<int>(players.size()); ++k) {
            if (players[k].team != d.team || players[k].role != Role::Defender)
                continue;
            const float dk = (flat(players[k].position) - flat(opp.position)).length();
            if (dk < ownerDist) { ownerDist = dk; owner = k; }
        }
        if (owner != defender)
            continue;

        // Parmi les adversaires dont on est responsable, marquer le plus dangereux
        // (le plus avancé vers notre but).
        const float danger = -(attackDir * opp.position.x());
        if (danger > bestDanger) { bestDanger = danger; best = o; }
    }
    return best;
}

PlayerAction AIController::compute(const std::vector<Player> &players,
                                  const Ball &ball, int index)
{
    PlayerAction a;
    const Player &p = players[index];
    const int team = p.team;
    const float attackDir = attackDirFor(team);
    const float attackX = attackDir * GameWorld::kHalfLength;
    const float ownX = -attackX;
    const QVector3D goalCenter(attackX, 0.0f, 0.0f);

    const QVector3D pXZ = flat(p.position);
    const QVector3D ballXZ = flat(ball.position);

    // --- Gardien : reste sur sa ligne, suit le ballon en Z, sort si menacé.
    if (p.role == Role::Goalkeeper) {
        QVector3D target(ownX + attackDir * 2.0f, 0.0f,
                         std::clamp(ball.position.z(),
                                    -GameWorld::kGoalHalfWidth - 1.0f,
                                    GameWorld::kGoalHalfWidth + 1.0f));
        // Le ballon est-il dans notre moitié (côté de notre but) ?
        const bool ballInOwnThird = (attackDir * ball.position.x()) < -20.0f;
        if (ballInOwnThird && (ballXZ - pXZ).length() < 8.0f)
            target = ballXZ;
        a.moveDir = dirTo(pXZ, target);
        a.kick = true;
        a.kickDir = aimWithNoise(QVector3D(attackDir, 0.0f, 0.0f));
        a.kickPower = 14.0f;
        a.kickLoft = 2.0f;
        return a;
    }

    const int chaser = teamChaser(players, ball, team);
    const bool isChaser = (index == chaser);
    const float distToBall = (ballXZ - pXZ).length();
    const float contact = p.radius + ball.radius;

    if (isChaser) {
        if (distToBall < contact + 0.5f) {
            const float distGoal = (goalCenter - pXZ).length();
            const bool aligned = std::abs(p.position.z()) < 18.0f;

            if (distGoal < shootRange_ && aligned) {
                a.kick = true;
                a.kickDir = aimWithNoise(dirTo(pXZ, goalCenter));
                a.kickPower = kShootPowerBase;
                a.kickLoft = 1.5f;
            } else {
                // Chercher une passe en profondeur si sous pression OU si un
                // coéquipier bien mieux placé est démarqué.
                const int mate = bestPassTarget(players, index);
                const bool pressed = underPressure(players, index);
                if (mate >= 0 && (pressed || (attackDir * (players[mate].position.x() - p.position.x())) > 12.0f)) {
                    // Passe menée dans l'espace devant le receveur (une-deux / appel).
                    QVector3D mXZ = flat(players[mate].position);
                    mXZ.setX(mXZ.x() + attackDir * 3.0f);
                    a.kick = true;
                    a.kickDir = aimWithNoise(dirTo(pXZ, mXZ));
                    a.kickPower = std::clamp((mXZ - pXZ).length() * 0.95f, 8.0f, 17.0f);
                    a.kickLoft = 1.0f;
                } else {
                    // Conduite vers le but en évitant l'adversaire le plus proche.
                    QVector3D toGoal = dirTo(pXZ, goalCenter);
                    const int opp = nearestOpponent(players, p.position, team);
                    if (opp >= 0) {
                        const QVector3D toOpp = flat(players[opp].position) - pXZ;
                        if (toOpp.length() < 5.0f && !toOpp.isNull()) {
                            // esquive : composante perpendiculaire à l'adversaire
                            const QVector3D away = (pXZ - flat(players[opp].position)).normalized();
                            toGoal = (toGoal + away * 0.7f);
                            if (!toGoal.isNull()) toGoal.normalize();
                        }
                    }
                    a.moveDir = toGoal;
                    a.sprint = chaserSprints_;
                    a.speedScale = 1.12f;   // conduite dynamique
                }
            }
        } else {
            const QVector3D intercept = ballXZ + flat(ball.velocity) * 0.3f;
            a.moveDir = dirTo(pXZ, intercept);
            a.sprint = chaserSprints_;
        }
    } else {
        // --- Joueur sans ballon : prend des initiatives (bloc, marquage,
        // soutien, appels) au lieu de rester sur sa position de formation.
        const int possTeam = possessingTeam(players, ball);
        const bool attacking = (possTeam == team);
        const int support = teamSupport(players, ball, team, chaser);
        const bool isSupport = (index == support);

        const QVector3D target = offBallTarget(players, ball, index, attacking, isSupport);
        const float dist = (target - pXZ).length();
        if (dist > 1.2f) {
            a.moveDir = dirTo(pXZ, target);
            // Sprint pour récupérer en défense ou pour les appels lointains.
            a.sprint = chaserSprints_ && dist > 8.0f;
        }
    }

    return a;
}
