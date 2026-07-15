#pragma once

#include <QSoundEffect>
#include <QElapsedTimer>

// Joue les effets sonores du jeu (sifflet, frappe, but).
// Les fichiers sont chargés au démarrage depuis le dossier "sounds/" situé à
// côté de l'exécutable. S'ils sont absents, les appels sont simplement
// silencieux : le jeu fonctionne sans dépendre des assets audio.
class SoundManager {
public:
    SoundManager();

    void playWhistle();
    void playKick();
    void playGoal();
    void playCheer();           // cri de joie / ovation sur but
    void setCrowd(bool on);      // ambiance de foule en boucle

private:
    void load(QSoundEffect &effect, const QString &fileName);

    QSoundEffect whistle_;
    QSoundEffect kick_;
    QSoundEffect goal_;
    QSoundEffect cheer_;
    QSoundEffect crowd_;
    bool crowdOn_ = false;

    QElapsedTimer kickClock_;
    qint64 lastKickMs_ = -1000;
};
