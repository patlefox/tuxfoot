#include "audio/SoundManager.h"

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QStringList>
#include <QUrl>

SoundManager::SoundManager()
{
    // Fichiers optionnels dans <exécutable>/sounds/
    load(whistle_, "sifflet.wav");
    load(kick_, "frappe.wav");
    load(goal_, "but.wav");
    load(cheer_, "ovation.wav");
    load(crowd_, "foule.wav");

    // Ambiance de foule : boucle continue, volume modéré.
    crowd_.setLoopCount(QSoundEffect::Infinite);
    crowd_.setVolume(0.07);      // ambiance très discrète
    goal_.setVolume(0.35);       // corne de but plus douce
    cheer_.setVolume(0.4);       // ovation plus douce
    kickClock_.start();
}

void SoundManager::load(QSoundEffect &effect, const QString &fileName)
{
    // On cherche les sons à côté de l'exécutable (dev) puis dans les
    // emplacements d'installation système (paquet .deb / Arch).
    const QString appDir = QCoreApplication::applicationDirPath();
    const QStringList bases = {
        appDir + "/sounds/",
        appDir + "/../share/tuxfoot/sounds/",
        "/usr/share/tuxfoot/sounds/",
        "/usr/local/share/tuxfoot/sounds/",
    };
    for (const QString &base : bases) {
        const QString path = base + fileName;
        if (QFileInfo::exists(path)) {
            effect.setSource(QUrl::fromLocalFile(path));
            return;
        }
    }
}

void SoundManager::playWhistle()
{
    if (whistle_.source().isValid())
        whistle_.play();
}

void SoundManager::playKick()
{
    if (!kick_.source().isValid())
        return;
    // Anti-rebond : pas deux frappes rapprochées de moins de 110 ms.
    const qint64 now = kickClock_.elapsed();
    if (now - lastKickMs_ < 110)
        return;
    lastKickMs_ = now;
    kick_.play();
}

void SoundManager::playGoal()
{
    if (goal_.source().isValid())
        goal_.play();
}

void SoundManager::playCheer()
{
    if (cheer_.source().isValid())
        cheer_.play();
}

void SoundManager::setCrowd(bool on)
{
    if (on == crowdOn_)
        return;
    crowdOn_ = on;
    if (!crowd_.source().isValid())
        return;
    if (on)
        crowd_.play();
    else
        crowd_.stop();
}
