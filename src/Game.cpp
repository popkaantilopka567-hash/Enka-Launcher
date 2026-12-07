#include "Game.h"
#include "Platform.h"

#include <QCoreApplication>
#include <QDir>
#include <QPointer>
#include <QRegularExpression>

Game::Game(Config *cfg, InstanceModel *instances, VersionModel *versions, AccountManager *accounts,
           Loaders *loaders, QObject *parent)
    : QObject(parent), m_cfg(cfg), m_accounts(accounts), m_instances(instances) {
    m_java = new JavaManager(cfg, this);
    m_installer = new Installer(cfg, versions, loaders, m_java, this);
    connect(m_installer, &Installer::log, this, &Game::appendLog);

    connect(m_installer, &Installer::status, this, &Game::setStatus);
    connect(m_installer, &Installer::progress, this, [this](double p) {
        m_progress = p;
        emit progressChanged();
    });
    connect(m_installer, &Installer::finished, this, &Game::onPrepared);

    m_logTimer.setInterval(80);
    connect(&m_logTimer, &QTimer::timeout, this, &Game::flushLog);
}

void Game::setStatus(const QString &s) {
    if (s == m_status) return;
    m_status = s;
    emit stateChanged();
}

void Game::appendLog(const QString &s) {
    m_logBuf += s;
    if (!m_logTimer.isActive()) m_logTimer.start();
}

void Game::flushLog() {
    m_logTimer.stop();
    if (m_logBuf.isEmpty()) return;
    m_log += m_logBuf;
    if (m_log.size() > 400000) m_log = m_log.right(300000);
    emit logChunk(m_logBuf);
    m_logBuf.clear();
}

void Game::clearLog() {
    m_log.clear();
    m_logBuf.clear();
    emit logChunk(QString()); // empty chunk => QML clears its view
}

void Game::launch(const QString &id) {
    if (m_busy) return;
    const Instance *i = m_instances->find(id);
    if (!i) return;
    m_inst = *i;
    m_activeId = id;
    m_activeName = i->name;
    m_busy = true;
    m_progress = 0;
    m_status = tr("Подготовка…");
    emit progressChanged();
    emit stateChanged();
    appendLog(QStringLiteral("\n=== %1 — Minecraft %2 (%3) ===\n").arg(i->name, i->version, i->loader));
    m_installer->prepare(m_inst);
}

void Game::finish(const QString &status) {
    m_busy = false;
    m_status = status;
    m_progress = 0;
    emit progressChanged();
    emit stateChanged();
}

void Game::onPrepared(const Prepared &p) {
    if (!m_busy) return;
    if (!p.ok) {
        if (p.error == "cancelled") {
            appendLog("Cancelled.\n");
            finish({});
            return;
        }
        appendLog("ERROR: " + p.error + "\n");
        finish({});
        emit failed(p.error);
        return;
    }
    m_prep = p;
    setStatus(tr("Ищу Java %1…").arg(p.javaMajor));
    const QString user = m_inst.javaPath.isEmpty() ? m_cfg->javaPath() : m_inst.javaPath;
    m_java->find(p.javaMajor, user, [this](QString path, int major) {
        if (!m_busy) return;
        if (!path.isEmpty()) {
            appendLog(QStringLiteral("Using Java %1: %2\n").arg(major).arg(path));
            startProcess(path);
            return;
        }
        setStatus(tr("Скачиваю Java %1…").arg(m_prep.javaMajor));
        appendLog(QStringLiteral("No suitable Java found, downloading Temurin %1…\n").arg(m_prep.javaMajor));
        connect(m_java, &JavaManager::installProgress, this, [this](double f) {
            m_progress = f;
            emit progressChanged();
        });
        m_java->install(m_prep.javaMajor, [this](QString exe, QString err) {
            m_java->disconnect(this);
            if (!m_busy) return;
            if (exe.isEmpty()) {
                appendLog("ERROR: " + err + "\n");
                finish({});
                emit failed(err);
                return;
            }
            startProcess(exe);
        });
    });
}

void Game::startProcess(const QString &java) {
    setStatus(tr("Вход в аккаунт…"));
    m_accounts->prepareLaunch([this, java](const AuthInfo &auth) {
        if (!m_busy) return;
        if (!auth.ok) {
            appendLog("ERROR: " + auth.error + "\n");
            finish({});
            emit failed(auth.error);
            return;
        }
        doStart(java, auth);
    });
}

void Game::doStart(const QString &java, const AuthInfo &auth) {
    const Prepared &p = m_prep;
    const QString gameDir = m_instances->gameDir(m_inst.id);
    const int mem = m_inst.memoryMb > 0 ? m_inst.memoryMb : m_cfg->memoryMb();

    const QHash<QString, QString> vars = {
        {"auth_player_name", auth.name},
        {"auth_uuid", auth.uuid},
        {"auth_access_token", auth.token},
        {"auth_session", auth.token},
        {"auth_xuid", "0"},
        {"clientid", "0"},
        {"user_type", auth.userType},
        {"user_properties", "{}"},
        {"version_name", p.versionName},
        {"version_type", p.versionType},
        {"game_directory", gameDir},
        {"assets_root", p.assetsRoot},
        {"game_assets", p.gameAssets},
        {"assets_index_name", p.assetIndexId},
        {"natives_directory", p.nativesDir},
        {"library_directory", m_cfg->dir("libraries")},
        {"classpath", p.classpath.join(Platform::classpathSeparator())},
        {"classpath_separator", Platform::classpathSeparator()},
        {"launcher_name", "EnkaLauncher"},
        {"launcher_version", QCoreApplication::applicationVersion()},
    };
    auto subst = [&vars](QString s) {
        static const QRegularExpression re(QStringLiteral("\\$\\{([^}]+)\\}"));
        QString out;
        int last = 0;
        auto it = re.globalMatch(s);
        while (it.hasNext()) {
            const auto m = it.next();
            out += s.mid(last, m.capturedStart() - last);
            out += vars.value(m.captured(1), QStringLiteral("0"));
            last = m.capturedEnd();
        }
        return out + s.mid(last);
    };

    QStringList args;
    args << QStringLiteral("-Xmx%1M").arg(mem) << QStringLiteral("-Xms%1M").arg(qMin(512, mem));
#if defined(Q_OS_MACOS)
    args << QStringLiteral("-XstartOnFirstThread");
#endif
    if (!p.loggingArg.isEmpty()) args << p.loggingArg;
    for (const QString &a : p.jvmTemplates) args << subst(a);
    args << p.mainClass;
    for (const QString &a : p.gameTemplates) args << subst(a);

    m_proc = new QProcess(this);
    m_proc->setProgram(java);
    m_proc->setArguments(args);
    m_proc->setWorkingDirectory(gameDir);
    m_proc->setProcessChannelMode(QProcess::MergedChannels);
    connect(m_proc, &QProcess::readyRead, this, [this] {
        appendLog(QString::fromUtf8(m_proc->readAll()));
    });
    connect(m_proc, &QProcess::errorOccurred, this, [this](QProcess::ProcessError e) {
        if (e != QProcess::FailedToStart) return;
        const QString msg = tr("Не удалось запустить Java: %1").arg(m_proc->errorString());
        appendLog("ERROR: " + msg + "\n");
        m_proc->deleteLater();
        m_proc = nullptr;
        finish({});
        emit failed(msg);
    });
    connect(m_proc, &QProcess::finished, this, [this](int code, QProcess::ExitStatus st) {
        appendLog(QStringLiteral("\n--- Game exited with code %1 ---\n").arg(code));
        flushLog();
        m_instances->addPlaytime(m_inst.id, m_clock.elapsed() / 1000);
        m_proc->deleteLater();
        m_proc = nullptr;
        finish({});
        if (st == QProcess::CrashExit || code != 0)
            emit failed(tr("Игра завершилась с кодом %1. Подробности — в консоли.").arg(code));
    });

    m_clock.start();
    m_progress = 1;
    emit progressChanged();
    setStatus(tr("Игра запущена: %1").arg(m_inst.name));
    appendLog(QStringLiteral("Launching %1 (%2 MB)\n").arg(p.mainClass).arg(mem));
    m_proc->start();
    emit stateChanged();
}

void Game::stop() {
    if (m_proc && m_proc->state() != QProcess::NotRunning) {
        m_proc->terminate();
        QTimer::singleShot(4000, m_proc, [p = QPointer<QProcess>(m_proc)] {
            if (p && p->state() != QProcess::NotRunning) p->kill();
        });
        return;
    }
    if (m_busy) m_installer->cancel();
}
