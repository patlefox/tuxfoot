#pragma once

#include <QObject>
#include <QMap>
#include <QString>

class GameWorld;

// Configuration des touches, persistée dans un fichier JSON
// (~/.config/TuxFoot/keys.json). Exposée à QML sous le nom "keys".
// Actions : "up", "down", "left", "right", "sprint", "kick".
class KeyConfig : public QObject {
    Q_OBJECT
    Q_PROPERTY(int revision READ revision NOTIFY changed)
    Q_PROPERTY(QString teamName READ teamName WRITE setTeamName NOTIFY changed)
    Q_PROPERTY(QString teamName2 READ teamName2 WRITE setTeamName2 NOTIFY changed)
    Q_PROPERTY(int matchMinutes READ matchMinutes WRITE setMatchMinutes NOTIFY changed)
public:
    explicit KeyConfig(GameWorld *world, QObject *parent = nullptr);

    int revision() const { return revision_; }
    QString teamName() const { return teamName_; }
    QString teamName2() const { return teamName2_; }
    int matchMinutes() const { return matchMinutes_; }
    Q_INVOKABLE void setTeamName(const QString &name);
    Q_INVOKABLE void setTeamName2(const QString &name);
    Q_INVOKABLE void setMatchMinutes(int minutes);

    Q_INVOKABLE int key(int player, const QString &action) const;
    Q_INVOKABLE QString keyLabel(int player, const QString &action) const;
    Q_INVOKABLE QString labelForKey(int keyCode) const;
    Q_INVOKABLE void setKey(int player, const QString &action, int keyCode);
    Q_INVOKABLE void resetDefaults();

signals:
    void changed();

private:
    void setDefaults();
    void loadFromFile();
    void save() const;
    void apply();                 // pousse les mappings vers le moteur
    QString filePath() const;

    GameWorld *world_;
    QMap<QString, int> p1_;
    QMap<QString, int> p2_;
    QString teamName_;
    QString teamName2_;
    int matchMinutes_ = 5;      // durée totale du match (minutes), défaut 5
    int revision_ = 0;
};
