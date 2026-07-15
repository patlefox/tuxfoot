#pragma once

#include <vector>
#include <random>

#include "model/Player.h"
#include "model/Ball.h"
#include "core/Action.h"

// Niveau de difficulté de l'IA.
enum class Difficulty { Easy, Normal, Hard };

// Décide de l'action d'un joueur IA à partir de l'état du monde.
// Niveau individuel : poursuite, dribble, passe, tir, gardien.
// Niveau collectif : un seul "chasseur" par équipe, les autres tiennent la
// formation. La difficulté module bruit de visée, pressing, portée de tir.
class AIController {
public:
    AIController();

    void setDifficulty(Difficulty d);
    void setAttackDir0(int d) { dir0_ = d; }   // sens d'attaque de l'équipe A (+1/-1)

    PlayerAction compute(const std::vector<Player> &players,
                         const Ball &ball, int index);

private:
    int teamChaser(const std::vector<Player> &players,
                   const Ball &ball, int team) const;
    // 2e joueur de champ le plus proche du ballon (le "soutien").
    int teamSupport(const std::vector<Player> &players,
                    const Ball &ball, int team, int exclude) const;
    // Équipe qui a (ou dispute) le ballon.
    int possessingTeam(const std::vector<Player> &players, const Ball &ball) const;
    // Adversaire de champ le plus proche d'une position.
    int nearestOpponent(const std::vector<Player> &players,
                        const QVector3D &pos, int team) const;
    int bestPassTarget(const std::vector<Player> &players, int passer) const;
    bool underPressure(const std::vector<Player> &players, int index) const;

    // Adversaire dont ce défenseur est responsable (marquage sans doublon).
    int markAssignment(const std::vector<Player> &players, int defender) const;
    // Joueur qui a actuellement le ballon (dans sa zone de contrôle), ou -1.
    int ballOwner(const std::vector<Player> &players, const Ball &ball) const;
    // Défenseur de l'équipe le plus proche d'un joueur cible.
    int nearestDefenderTo(const std::vector<Player> &players, int target, int team) const;
    // Un adversaire est-il proche du segment de passe from→to ?
    bool laneBlocked(const std::vector<Player> &players, int team,
                     const QVector3D &from, const QVector3D &to) const;

    // Cible de repli/montée du bloc équipe pour un joueur sans ballon.
    QVector3D offBallTarget(const std::vector<Player> &players, const Ball &ball,
                            int index, bool attacking, bool isSupport) const;

    // Applique le bruit de visée (imprécision) à une direction de frappe.
    QVector3D aimWithNoise(const QVector3D &dir);

    // Sens d'attaque : +1 = équipe A vers +X (défaut), inversé à la mi-temps.
    float attackDirFor(int team) const { return (team == 0 ? dir0_ : -dir0_); }
    int dir0_ = 1;

    Difficulty diff_ = Difficulty::Normal;
    float aimNoise_ = 0.10f;    // amplitude d'imprécision (radians)
    float pressDist_ = 3.5f;    // distance de pressing (m)
    float shootRange_ = 24.0f;  // portée de tir (m)
    bool chaserSprints_ = true;

    std::mt19937 rng_{ std::random_device{}() };
};
