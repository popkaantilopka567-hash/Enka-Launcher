#include "JavaManager.h"
#include "Downloader.h"
#include "Platform.h"

#include <QDir>
#include <QDirIterator>
#include <QFutureWatcher>
#include <QProcess>
#include <QRegularExpression>
#include <QSet>
#include <QStandardPaths>
#include <QtConcurrent>
#include <private/qzipreader_p.h>

JavaManager::JavaManager(Config *cfg, QObject *parent) : QObject(parent), m_cfg(cfg) {}

int JavaManager::probe(const QString &exe) {
    QProcess p;
    p.setProcessChannelMode(QProcess::MergedChannels);
    p.start(exe, {QStringLiteral("-version")});
    if (!p.waitForFinished(6000)) {
        p.kill();
        return 0;
    }
    static const QRegularExpression re(QStringLiteral("version \"(\\d+)(?:\\.(\\d+))?"));
    const auto m = re.match(QString::fromLocal8Bit(p.readAll()));
    if (!m.hasMatch()) return 0;
    int major = m.captured(1).toInt();
    if (major == 1) major = m.captured(2).toInt(); // "1.8.0_xxx" -> 8
    return major;
}

QStringList JavaManager::candidates() const {
    QStringList out;
    const QString exe = Platform::javaBinary();
    auto addHome = [&](const QString &home) {
        const QString p = home + "/bin/" + exe;
        if (QFileInfo::exists(p)) out << p;
    };
    auto addChildren = [&](const QString &parent, const QString &sub = QString()) {
        const QDir d(parent);
        for (const QString &c : d.entryList(QDir::Dirs | QDir::NoDotAndDotDot))
            addHome(d.filePath(c) + sub);
    };

    // 1) runtimes downloaded by this launcher
    const QDir mine(m_cfg->dir("java"));
    for (const QString &c : mine.entryList(QDir::Dirs | QDir::NoDotAndDotDot)) {
        QDirIterator it(mine.filePath(c), {exe}, QDir::Files, QDirIterator::Subdirectories);
        while (it.hasNext()) {
            const QString p = it.next();
            if (p.endsWith("/bin/" + exe)) out << p;
        }
    }
    // 2) JAVA_HOME and PATH
    const QString jh = qEnvironmentVariable("JAVA_HOME");
    if (!jh.isEmpty()) addHome(jh);
    const QString onPath = QStandardPaths::findExecutable(QStringLiteral("java"));
    if (!onPath.isEmpty()) out << onPath;
    // 3) well-known install locations
#if defined(Q_OS_WIN)
    for (const char *var : {"ProgramFiles", "ProgramFiles(x86)", "LOCALAPPDATA"}) {
        const QString pf = qEnvironmentVariable(var);
        if (pf.isEmpty()) continue;
        for (const char *vendor : {"Java", "Eclipse Adoptium", "Microsoft", "Zulu", "BellSoft",
                                   "Amazon Corretto", "Semeru", "Programs/Eclipse Adoptium"})
            addChildren(pf + "/" + vendor);
    }
#elif defined(Q_OS_MACOS)
    addChildren("/Library/Java/JavaVirtualMachines", "/Contents/Home");
    addChildren(QDir::homePath() + "/Library/Java/JavaVirtualMachines", "/Contents/Home");
#else
    addChildren("/usr/lib/jvm");
    addChildren("/usr/lib64/jvm");
    addChildren("/opt/java");
#endif
    addChildren(QDir::homePath() + "/.jdks");
    addChildren(QDir::homePath() + "/.sdkman/candidates/java");
    return out;
}

void JavaManager::find(int required, const QString &userPath, std::function<void(QString, int)> cb) {
    const QStringList cands = candidates();
    auto *w = new QFutureWatcher<QPair<QString, int>>(this);
    connect(w, &QFutureWatcher<QPair<QString, int>>::finished, this, [w, cb] {
        const auto r = w->result();
        w->deleteLater();
        cb(r.first, r.second);
    });
    w->setFuture(QtConcurrent::run([required, userPath, cands]() -> QPair<QString, int> {
        if (!userPath.isEmpty()) {
            const int m = probe(userPath);
            if (m > 0) return {userPath, m};
        }
        // Java 8-era versions want exactly 8; newer ones accept anything >= the requirement.
        auto fits = [required](int m) { return required <= 8 ? m == 8 : m >= required; };
        QSet<QString> seen;
        QString best;
        int bestMajor = 0;
        for (const QString &c : cands) {
            const QString canon = QFileInfo(c).canonicalFilePath();
            if (canon.isEmpty() || seen.contains(canon)) continue;
            seen.insert(canon);
            const int m = probe(c);
            if (m <= 0 || !fits(m)) continue;
            if (bestMajor == 0 || (m == required) || (bestMajor != required && m < bestMajor)) {
                best = c;
                bestMajor = m;
            }
        }
        return {best, bestMajor};
    }));
}

void JavaManager::install(int major, std::function<void(QString, QString)> cb) {
    if (major == 16) major = 17; // no Temurin 16 builds worth shipping
    const QString root = m_cfg->dir("java") + "/" + QString::number(major);
    QDir(root).removeRecursively();
    QDir().mkpath(root);

#if defined(Q_OS_WIN)
    const QString os = "windows", ext = "zip";
#elif defined(Q_OS_MACOS)
    const QString os = "mac", ext = "tar.gz";
#else
    const QString os = "linux", ext = "tar.gz";
#endif
    const QString arch = Platform::cpuArch().contains("arm") ? "aarch64" : "x64";
    const QString archive = m_cfg->dir("java") + "/jre-" + QString::number(major) + "." + ext;
    const QUrl url(QStringLiteral("https://api.adoptium.net/v3/binary/latest/%1/ga/%2/%3/jre/hotspot/normal/eclipse")
                       .arg(major).arg(os, arch));

    auto *dl = new Downloader(1, this);
    connect(dl, &Downloader::bytesProgress, this, [this](qint64 got, qint64 total) {
        if (total > 0) emit installProgress(double(got) / double(total));
    });
    connect(dl, &Downloader::finished, this, [=](bool ok, const QString &err) {
        dl->deleteLater();
        if (!ok) { cb({}, tr("Java download failed: %1").arg(err)); return; }

        auto done = [=](bool extracted) {
            QFile::remove(archive);
            if (!extracted) { cb({}, tr("Could not extract Java archive")); return; }
            QDirIterator it(root, {Platform::javaBinary()}, QDir::Files, QDirIterator::Subdirectories);
            while (it.hasNext()) {
                const QString p = it.next();
                if (p.endsWith("/bin/" + Platform::javaBinary())) { cb(p, {}); return; }
            }
            cb({}, tr("Java executable not found in the downloaded archive"));
        };

        auto *tar = new QProcess(this);
        connect(tar, &QProcess::finished, this, [=](int code, QProcess::ExitStatus st) {
            tar->deleteLater();
            bool ok2 = code == 0 && st == QProcess::NormalExit;
#if defined(Q_OS_WIN)
            if (!ok2) { QZipReader zr(archive); ok2 = zr.extractAll(root); }
#endif
            done(ok2);
        });
        connect(tar, &QProcess::errorOccurred, this, [=](QProcess::ProcessError e) {
            if (e != QProcess::FailedToStart) return;
            tar->deleteLater();
            bool ok2 = false;
#if defined(Q_OS_WIN)
            { QZipReader zr(archive); ok2 = zr.extractAll(root); }
#endif
            done(ok2);
        });
        tar->start(QStringLiteral("tar"), {QStringLiteral("-xf"), archive, QStringLiteral("-C"), root});
    });
    DlJob j;
    j.url = url;
    j.path = archive;
    QFile::remove(archive);
    dl->start({j});
}
