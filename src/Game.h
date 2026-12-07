#pragma once
#include "Accounts.h"
#include "Config.h"
#include "Installer.h"
#include "Instances.h"
#include "JavaManager.h"
#include "Loaders.h"
#include "Versions.h"

#include <QElapsedTimer>
#include <QProcess>
#include <QTimer>

// Orchestrates: install -> find Java -> run, and streams the game log to QML.
class Game : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool busy READ busy NOTIFY stateChanged)
    Q_PROPERTY(bool running READ running NOTIFY stateChanged)
    Q_PROPERTY(QString status READ status NOTIFY stateChanged)
    Q_PROPERTY(double progress READ progress NOTIFY progressChanged)
    Q_PROPERTY(QString activeId READ activeId NOTIFY stateChanged)
    Q_PROPERTY(QString activeName READ activeName NOTIFY stateChanged)

public:
    Game(Config *cfg, InstanceModel *instances, VersionModel *versions, AccountManager *accounts,
         Loaders *loaders, QObject *parent = nullptr);

    bool busy() const { return m_busy; }
    bool running() const { return m_proc && m_proc->state() != QProcess::NotRunning; }
    QString status() const { return m_status; }
    double progress() const { return m_progress; }
    QString activeId() const { return m_activeId; }
    QString activeName() const { return m_activeName; }

    Q_INVOKABLE void launch(const QString &instanceId);
    Q_INVOKABLE void stop();
    Q_INVOKABLE void clearLog();
    Q_INVOKABLE QString log() const { return m_log; }

signals:
    void stateChanged();
    void progressChanged();
    void logChunk(const QString &text);
    void failed(const QString &message);

private:
    void onPrepared(const Prepared &p);
    void startProcess(const QString &java);
    void doStart(const QString &java, const AuthInfo &auth);
    void finish(const QString &status);
    void setStatus(const QString &s);
    void appendLog(const QString &s);
    void flushLog();

    Config *m_cfg;
    AccountManager *m_accounts;
    InstanceModel *m_instances;
    Installer *m_installer;
    JavaManager *m_java;
    QProcess *m_proc = nullptr;
    QTimer m_logTimer;
    QString m_logBuf, m_log;
    QElapsedTimer m_clock;
    Instance m_inst;
    Prepared m_prep;
    QString m_status, m_activeId, m_activeName;
    double m_progress = 0;
    bool m_busy = false;
};
