#pragma once
#include <QObject>
#include <functional>

// Finds the newest suitable mod-loader version for a Minecraft version
// (Fabric, Quilt, Forge, NeoForge) and exposes a "can this combination be created?" check to QML.
class Loaders : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString state READ state NOTIFY changed)       // idle | checking | ok | none | error
    Q_PROPERTY(QString resolved READ resolved NOTIFY changed) // e.g. "47.3.0"
public:
    using Cb = std::function<void(const QString &version, const QString &error)>;
    explicit Loaders(QObject *parent = nullptr) : QObject(parent) {}

    QString state() const { return m_state; }
    QString resolved() const { return m_resolved; }

    Q_INVOKABLE void check(const QString &loader, const QString &mc);
    Q_INVOKABLE static QString displayName(const QString &loader);

    // Asynchronous. cb gets (version, "") or ("", error). Error "none" = no build for this MC version.
    void resolve(const QString &loader, const QString &mc, Cb cb);

    // Full Forge version string used in maven paths: "<mc>-<forge>" (+ "-<mc>" for a few old releases)
    static QString forgeFull(const QString &mc, const QString &forgeVersion);

signals:
    void changed();

private:
    QString m_state = QStringLiteral("idle");
    QString m_resolved;
    int m_gen = 0;
};
