#pragma once
#include "Config.h"
#include "Downloader.h"
#include "Instances.h"
#include "JavaManager.h"
#include "Loaders.h"
#include "Versions.h"

#include <QJsonObject>
#include <QProcess>
#include <QSharedPointer>
#include <QStringList>
#include <functional>

// Everything the game runner needs after an instance has been installed.
struct Prepared {
    bool ok = false;
    QString error;
    QString mainClass, versionName, versionType;
    QString assetIndexId, assetsRoot, gameAssets, nativesDir;
    QStringList classpath;
    QStringList jvmTemplates, gameTemplates; // still contain ${placeholders}
    QString loggingArg;
    int javaMajor = 8;
};

// Resolves version JSON (+ Fabric profile), downloads client, libraries, assets and natives.
class Installer : public QObject {
    Q_OBJECT
public:
    Installer(Config *cfg, VersionModel *versions, Loaders *loaders, JavaManager *java, QObject *parent = nullptr);

    void prepare(const Instance &inst);
    void cancel();

signals:
    void log(const QString &text);
    void status(const QString &text);
    void progress(double fraction);
    void finished(const Prepared &result);

private:
    struct Ctx;
    using CtxP = QSharedPointer<Ctx>;

    bool stale(const CtxP &c) const;
    void fetchBase(CtxP c);
    void fetchLoader(CtxP c);
    void fetchProfileLoader(CtxP c);   // Fabric / Quilt
    void installForgeLike(CtxP c);     // Forge / NeoForge via their installer
    void runInstaller(CtxP c, const QString &jar, const QString &marker);
    void finishForge(CtxP c, const QString &versionId, const QString &marker);
    bool installLegacyForge(CtxP c, const QString &jar, const QJsonObject &profile, const QString &marker);
    void plan(CtxP c);
    void downloadAssets(CtxP c);
    void finalize(CtxP c);
    void fail(const CtxP &c, const QString &error);
    void run(const QList<DlJob> &jobs, double from, double span, const QString &label,
             std::function<void(bool, QString)> done);

    Config *m_cfg;
    VersionModel *m_versions;
    Loaders *m_loaders;
    JavaManager *m_java;
    Downloader *m_dl = nullptr;
    QProcess *m_proc = nullptr;
    int m_gen = 0;
};
