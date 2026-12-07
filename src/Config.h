#pragma once
#include <QObject>
#include <QString>
#include <QTimer>

class Config : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString username READ username WRITE setUsername NOTIFY changed)
    Q_PROPERTY(QString uuid READ uuid NOTIFY changed)
    Q_PROPERTY(QString javaPath READ javaPath WRITE setJavaPath NOTIFY changed)
    Q_PROPERTY(int memoryMb READ memoryMb WRITE setMemoryMb NOTIFY changed)
    Q_PROPERTY(int theme READ theme WRITE setTheme NOTIFY changed)
    Q_PROPERTY(bool animations READ animations WRITE setAnimations NOTIFY changed)
    Q_PROPERTY(bool bgImage READ bgImage WRITE setBgImage NOTIFY changed)
    Q_PROPERTY(int maxDownloads READ maxDownloads WRITE setMaxDownloads NOTIFY changed)
    Q_PROPERTY(QString msClientId READ msClientId WRITE setMsClientId NOTIFY changed)
    Q_PROPERTY(QString dataDir READ dataDir CONSTANT)

public:
    explicit Config(QObject *parent = nullptr);

    QString username() const { return m_username; }
    QString uuid() const;
    QString javaPath() const { return m_javaPath; }
    int memoryMb() const { return m_memoryMb; }
    int theme() const { return m_theme; }
    bool animations() const { return m_animations; }
    bool bgImage() const { return m_bgImage; }
    int maxDownloads() const { return m_maxDownloads; }
    QString msClientId() const { return m_msClientId; }
    QString dataDir() const { return m_dataDir; }

    void setUsername(const QString &v);
    void setJavaPath(const QString &v);
    void setMemoryMb(int v);
    void setTheme(int v);
    void setAnimations(bool v);
    void setBgImage(bool v);
    void setMsClientId(const QString &v);
    void setMaxDownloads(int v);

    // <dataDir>/<sub>, created on demand
    QString dir(const QString &sub) const;

    Q_INVOKABLE void openDataDir() const;

signals:
    void changed();

private:
    void load();
    void touch();
    void save() const;

    QString m_dataDir;
    QString m_username = QStringLiteral("Player");
    QString m_javaPath;
    int m_memoryMb = 3072;
    int m_theme = 0;
    bool m_animations = true;
    bool m_bgImage = true;
    QString m_msClientId;
    int m_maxDownloads = 8;
    QTimer m_saveTimer;
};
