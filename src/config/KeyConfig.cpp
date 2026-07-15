#include "config/KeyConfig.h"

#include "core/GameWorld.h"
#include "input/InputManager.h"

#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QKeySequence>
#include <QStandardPaths>
#include <QtCore/qnamespace.h>

KeyConfig::KeyConfig(GameWorld *world, QObject *parent)
    : QObject(parent), world_(world)
{
    setDefaults();
    loadFromFile();
    apply();
}

void KeyConfig::setDefaults()
{
    p1_ = {
        { "up", Qt::Key_Z }, { "down", Qt::Key_S },
        { "left", Qt::Key_Q }, { "right", Qt::Key_D },
        { "sprint", Qt::Key_Shift }, { "kick", Qt::Key_Space },
    };
    p2_ = {
        { "up", Qt::Key_Up }, { "down", Qt::Key_Down },
        { "left", Qt::Key_Left }, { "right", Qt::Key_Right },
        { "sprint", Qt::Key_Control }, { "kick", Qt::Key_Return },
    };
}

QString KeyConfig::filePath() const
{
    QString dir = QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation);
    if (dir.isEmpty())
        dir = QDir::homePath() + "/.config/TuxFoot";
    QDir().mkpath(dir);
    return dir + "/keys.json";
}

static void readInto(QMap<QString, int> &m, const QJsonObject &o)
{
    for (const QString &action : m.keys()) {
        if (o.contains(action) && o.value(action).isDouble())
            m[action] = o.value(action).toInt();
    }
}

void KeyConfig::loadFromFile()
{
    QFile f(filePath());
    if (!f.open(QIODevice::ReadOnly))
        return;
    const QJsonDocument doc = QJsonDocument::fromJson(f.readAll());
    f.close();
    if (!doc.isObject())
        return;
    const QJsonObject root = doc.object();
    readInto(p1_, root.value("player1").toObject());
    readInto(p2_, root.value("player2").toObject());
    if (root.value("teamName").isString())
        teamName_ = root.value("teamName").toString();
    if (root.value("teamName2").isString())
        teamName2_ = root.value("teamName2").toString();
    if (root.value("matchMinutes").isDouble())
        matchMinutes_ = root.value("matchMinutes").toInt();
}

void KeyConfig::save() const
{
    QJsonObject o1, o2;
    for (auto it = p1_.constBegin(); it != p1_.constEnd(); ++it)
        o1.insert(it.key(), it.value());
    for (auto it = p2_.constBegin(); it != p2_.constEnd(); ++it)
        o2.insert(it.key(), it.value());

    QJsonObject root;
    root.insert("player1", o1);
    root.insert("player2", o2);
    root.insert("teamName", teamName_);
    root.insert("teamName2", teamName2_);
    root.insert("matchMinutes", matchMinutes_);

    QFile f(filePath());
    if (f.open(QIODevice::WriteOnly)) {
        f.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
        f.close();
    }
}

void KeyConfig::apply()
{
    auto build = [](const QMap<QString, int> &m) {
        KeyMapping k;
        k.up = m.value("up");
        k.down = m.value("down");
        k.left = m.value("left");
        k.right = m.value("right");
        k.sprint = m.value("sprint");
        k.kick = m.value("kick");
        k.kickAlt = -1;
        return k;
    };
    world_->input().setMapping(1, build(p1_));
    world_->input().setMapping(2, build(p2_));
}

int KeyConfig::key(int player, const QString &action) const
{
    return (player == 2 ? p2_ : p1_).value(action, -1);
}

QString KeyConfig::labelForKey(int keyCode) const
{
    if (keyCode <= 0)
        return QStringLiteral("—");
    const QString s = QKeySequence(keyCode).toString(QKeySequence::NativeText);
    return s.isEmpty() ? QString::number(keyCode) : s;
}

QString KeyConfig::keyLabel(int player, const QString &action) const
{
    return labelForKey(key(player, action));
}

void KeyConfig::setKey(int player, const QString &action, int keyCode)
{
    QMap<QString, int> &m = (player == 2) ? p2_ : p1_;
    if (!m.contains(action))
        return;
    m[action] = keyCode;
    ++revision_;
    apply();
    save();
    emit changed();
}

void KeyConfig::setTeamName(const QString &name)
{
    if (teamName_ == name)
        return;
    teamName_ = name;
    ++revision_;
    save();
    emit changed();
}

void KeyConfig::setTeamName2(const QString &name)
{
    if (teamName2_ == name)
        return;
    teamName2_ = name;
    ++revision_;
    save();
    emit changed();
}

void KeyConfig::setMatchMinutes(int minutes)
{
    if (minutes < 1) minutes = 1;
    if (matchMinutes_ == minutes)
        return;
    matchMinutes_ = minutes;
    ++revision_;
    save();
    emit changed();
}

void KeyConfig::resetDefaults()
{
    setDefaults();
    ++revision_;
    apply();
    save();
    emit changed();
}
