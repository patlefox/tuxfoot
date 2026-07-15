#pragma once

#include <QObject>
#include <QHash>
#include <QString>

// Localisation de l'interface.
// Détecte la langue du système via QLocale ; si elle n'est pas prise en
// charge, retombe sur l'anglais. Couvre les principales langues européennes.
// Exposé à QML sous le nom "i18n" : utiliser i18n.t("clé").
class Localization : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString lang READ lang CONSTANT)
public:
    explicit Localization(QObject *parent = nullptr);

    Q_INVOKABLE QString t(const QString &key) const;
    QString lang() const { return lang_; }

private:
    void buildDictionary();
    static QString detectLanguage(const QHash<QString, QHash<QString, QString>> &dict);

    QString lang_;
    QHash<QString, QHash<QString, QString>> dict_; // langue -> (clé -> texte)
};
