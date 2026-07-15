#pragma once

#include <vector>
#include <random>

#include "model/Player.h"
#include "model/Ball.h"
#include "input/InputManager.h"
#include "core/Action.h"
#include "ai/AIController.h"

// Mode de match.
enum class MatchMode {
    OnePlayer,   // 1 humain (équipe A) vs IA
    TwoCoop,     // 2 humains dans l'équipe A vs IA
    TwoVersus,   // 1 humain équipe A vs 1 humain équipe B
};

// Phase de jeu (machine à états globale).
enum class Phase {
    Menu,        // menu d'accueil
    Kickoff,     // décompte avant le coup d'envoi
    Playing,     // jeu en cours
    Paused,      // en pause
    HalfTime,    // mi-temps
    FullTime,    // fin du match
    Goal,        // célébration après un but
};

// Événements survenus depuis le dernier sync (pour le son).
struct FrameEvents {
    bool goal = false;
    bool whistle = false;
    bool kick = false;
};

// État du monde pour M5 : deux équipes de 5, 1 ou 2 joueurs humains, IA,
// score, caméra adaptative, et boucle de jeu complète (menu, chrono, pause,
// mi-temps, fin de match).
class GameWorld {
public:
    GameWorld();

    void fixedUpdate(double dt);

    // Commandes de la boucle de jeu.
    void startMatch(MatchMode mode, float halfSeconds, Difficulty difficulty);
    void togglePause();
    void continueGame();   // avance depuis mi-temps / fin de match
    void returnToMenu();   // ouvre le menu sans abandonner la partie
    void resumeMatch();    // reprend la partie mise en pause
    bool matchActive() const { return matchActive_; }

    FrameEvents consumeEvents();

    InputManager &input() { return input_; }
    const std::vector<Player> &players() const { return players_; }
    const Ball &ball() const { return ball_; }
    MatchMode mode() const { return mode_; }
    Difficulty difficulty() const { return difficulty_; }
    Phase phase() const { return phase_; }
    int half() const { return half_; }
    int timeLeftSeconds() const;
    int controlledA() const { return controlledA_; }
    int controlledB() const { return controlledB_; }
    int scoreA() const { return scoreA_; }
    int scoreB() const { return scoreB_; }
    float shotChargeFraction() const;   // 0..1 : charge de frappe en cours

    float camX() const { return camX_; }
    float camY() const { return camY_; }
    float camZ() const { return camZ_; }
    float camPitch() const { return camPitch_; }

    static constexpr float kHalfLength    = 52.5f;
    static constexpr float kHalfWidth     = 34.0f;
    static constexpr float kGoalHalfWidth = 3.66f;
    static constexpr float kGoalHeight    = 2.44f;

private:
    void setupTeams();
    void swapSides();          // inverse les camps (mi-temps)
    float attackDirTeam(int team) const { return (team == 0 ? dir0_ : -dir0_); }
    void simulate(double dt);
    void selectControlled();
    int nearestOutfield(int team, int exclude = -1) const;
    PlayerAction humanAction(int slot, int playerIndex, double dt);
    void applyMovement(Player &p, const PlayerAction &a, double dt);
    void separatePlayers();
    void resolvePossession(const std::vector<PlayerAction> &acts, double dt);
    void updateBall(double dt);
    void checkStuckBall(double dt);
    void updateCamera(double dt);
    void checkGoals();
    void resetKickoff();
    void clampToPitch(Player &p) const;

    std::vector<Player> players_;
    std::vector<float> kickCd_;
    float ballKickCd_ = 0.0f;   // délai global anti-rafale entre deux frappes
    float ballStuckTimer_ = 0.0f; // temps passé coincé dans une mêlée
    bool stuckToggle_ = false;    // alterne le côté du dégagement
    float chargeTime_[2] = {0.0f, 0.0f}; // charge de frappe par joueur humain
    Ball ball_;
    InputManager input_;
    AIController ai_;

    MatchMode mode_ = MatchMode::OnePlayer;
    Difficulty difficulty_ = Difficulty::Normal;
    Phase phase_ = Phase::Menu;
    Phase resumePhase_ = Phase::Playing;   // phase à restaurer en reprenant
    bool matchActive_ = false;             // une partie est-elle en cours ?
    float phaseTimer_ = 0.0f;
    float matchClock_ = 0.0f;
    float halfDuration_ = 120.0f;
    int half_ = 1;

    int controlledA_ = -1;
    int controlledB_ = -1;
    int scoreA_ = 0;
    int scoreB_ = 0;
    int dir0_ = 1;             // sens d'attaque de l'équipe A (+1 ou -1, selon la mi-temps)
    int kickoffTeam_ = 0;      // équipe qui engage au prochain coup d'envoi
    int initialKicker_ = 0;    // équipe qui a engagé en 1re mi-temps
    std::mt19937 rng_{ std::random_device{}() };

    FrameEvents events_;

    // Caméra : point focal et amplitude lissés pour un rendu télé fluide.
    float camX_ = 0.0f, camY_ = 40.0f, camZ_ = 60.0f, camPitch_ = -34.0f;
    float focusX_ = 0.0f, focusZ_ = 0.0f, extentS_ = 0.0f;

    static constexpr float kGravity       = 9.81f;
    static constexpr float kGroundDamp    = 0.35f;
    static constexpr float kKickPower     = 16.0f;
    static constexpr float kKickLoft      = 3.0f;
    static constexpr float kControlRange  = 0.35f;
    // Frappe dosée (jauge de puissance) du joueur humain.
    static constexpr float kMaxCharge     = 0.9f;   // durée d'appui pour le max (s)
    static constexpr float kKickMin       = 15.0f;  // frappe minimale (tap)
    static constexpr float kKickMax       = 27.0f;  // frappe maximale (charge pleine)
    static constexpr float kKickoffDelay  = 1.5f;
    static constexpr float kHalfTimePause = 3.0f;
    static constexpr float kGoalCelebration = 2.2f;
};
