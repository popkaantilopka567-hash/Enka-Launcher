#include "Installer.h"
#include "Net.h"
#include "Platform.h"

#include <QDir>
#include <QFileInfo>
#include <QHash>
#include <functional>
#include <memory>
#include <QRegularExpression>
#include <QSet>
#include <private/qzipreader_p.h>

namespace {

struct LibEntry {
    QString key, path, url, sha1;
    qint64 size = 0;
};
struct NativeEntry {
    QString path;
    QStringList excludes;
};

bool ruleMatches(const QJsonObject &r) {
    if (r.contains("os")) {
        const QJsonObject o = r["os"].toObject();
        if (o.contains("name") && o["name"].toString() != Platform::osName()) return false;
        if (o.contains("arch")) {
            const QString a = o["arch"].toString();
            const QString cpu = Platform::cpuArch();
            const bool match = a == "x86" ? cpu == "i386" : a == cpu;
            if (!match) return false;
        }
        if (o.contains("version")) {
            const QRegularExpression re(o["version"].toString());
            if (!re.match(QSysInfo::kernelVersion()).hasMatch()) return false;
        }
    }
    if (r.contains("features")) {
        // This launcher supports none of the optional features (demo, custom resolution, ...)
        const QJsonObject f = r["features"].toObject();
        for (auto it = f.begin(); it != f.end(); ++it)
            if (it.value().toBool()) return false;
    }
    return true;
}

bool allowed(const QJsonArray &rules) {
    if (rules.isEmpty()) return true;
    bool ok = false;
    for (const QJsonValue &v : rules) {
        const QJsonObject r = v.toObject();
        if (ruleMatches(r)) ok = r["action"].toString() == "allow";
    }
    return ok;
}

QStringList flatten(const QJsonArray &args) {
    QStringList out;
    for (const QJsonValue &v : args) {
        if (v.isString()) { out << v.toString(); continue; }
        const QJsonObject o = v.toObject();
        if (!allowed(o["rules"].toArray())) continue;
        const QJsonValue val = o["value"];
        if (val.isString()) out << val.toString();
        else for (const QJsonValue &x : val.toArray()) out << x.toString();
    }
    return out;
}

// group:artifact:version[:classifier] -> relative maven path
QString mavenPath(const QString &name, QString *keyOut) {
    const QStringList p = name.split(':');
    if (p.size() < 3) return {};
    QString g = p[0];
    g.replace('.', '/');
    QString v = p[2];
    QString ext = "jar";
    const int at = v.indexOf('@');
    if (at >= 0) { ext = v.mid(at + 1); v = v.left(at); }
    const QString cls = p.size() > 3 ? "-" + p[3] : QString();
    if (keyOut) *keyOut = p[0] + ":" + p[1] + (p.size() > 3 ? ":" + p[3] : QString());
    return g + "/" + p[1] + "/" + v + "/" + p[1] + "-" + v + cls + "." + ext;
}

} // namespace

struct Installer::Ctx {
    int gen = 0;
    Instance inst;
    QJsonObject base, loader, merged;
    Prepared p;
    QList<NativeEntry> natives;
    QString mcDir; // meta/versions/<id>
};

Installer::Installer(Config *cfg, VersionModel *versions, Loaders *loaders, JavaManager *java, QObject *parent)
    : QObject(parent), m_cfg(cfg), m_versions(versions), m_loaders(loaders), m_java(java) {}

bool Installer::stale(const CtxP &c) const { return c->gen != m_gen; }

void Installer::prepare(const Instance &inst) {
    auto c = CtxP::create();
    c->gen = ++m_gen;
    c->inst = inst;
    c->mcDir = m_cfg->dir("versions/" + inst.version); // shared "minecraft root" = data dir (needed by Forge installers)
    emit status(tr("Fetching version data…"));
    emit progress(0);
    fetchBase(c);
}

void Installer::cancel() {
    ++m_gen;
    if (m_proc) {
        m_proc->disconnect(this);
        m_proc->kill();
        m_proc->deleteLater();
        m_proc = nullptr;
    }
    if (m_dl) {
        m_dl->cancel();
        m_dl->deleteLater();
        m_dl = nullptr;
    }
    Prepared p;
    p.error = QStringLiteral("cancelled");
    emit finished(p);
}

void Installer::fail(const CtxP &c, const QString &error) {
    if (stale(c)) return;
    ++m_gen;
    Prepared p;
    p.error = error;
    emit finished(p);
}

void Installer::fetchBase(CtxP c) {
    const QString file = c->mcDir + "/" + c->inst.version + ".json";
    if (QFile::exists(file)) {
        c->base = Net::readJsonFile(file);
        if (!c->base.isEmpty()) { fetchLoader(c); return; }
    }
    const QString url = m_versions->urlFor(c->inst.version);
    if (url.isEmpty()) {
        fail(c, tr("Unknown Minecraft version “%1”. Check your connection and reopen the launcher.")
                    .arg(c->inst.version));
        return;
    }
    Net::getFile(QUrl(url), file, this, [this, c, file](bool ok, const QString &err) {
        if (stale(c)) return;
        if (!ok) { fail(c, err); return; }
        c->base = Net::readJsonFile(file);
        fetchLoader(c);
    });
}

void Installer::fetchLoader(CtxP c) {
    const QString L = c->inst.loader;
    if (L == "fabric" || L == "quilt") fetchProfileLoader(c);
    else if (L == "forge" || L == "neoforge") installForgeLike(c);
    else plan(c);
}

// ---- Fabric / Quilt: the meta server hands out a ready launcher profile ------------------------
void Installer::fetchProfileLoader(CtxP c) {
    const QString L = c->inst.loader;
    const QString file = m_cfg->dir("instances/" + c->inst.id) + "/loader-" + L + ".json";
    if (QFile::exists(file)) {
        c->loader = Net::readJsonFile(file);
        if (!c->loader.isEmpty()) { plan(c); return; }
    }
    emit status(tr("Подбираю версию %1…").arg(Loaders::displayName(L)));
    const QString mc = c->inst.version;
    m_loaders->resolve(L, mc, [this, c, L, mc, file](const QString &ver, const QString &err) {
        if (stale(c)) return;
        if (err == "none") { fail(c, tr("%1 не поддерживает Minecraft %2").arg(Loaders::displayName(L), mc)); return; }
        if (!err.isEmpty()) { fail(c, err); return; }
        const QString url = L == "fabric"
            ? QStringLiteral("https://meta.fabricmc.net/v2/versions/loader/%1/%2/profile/json").arg(mc, ver)
            : QStringLiteral("https://meta.quiltmc.org/v3/versions/loader/%1/%2/profile/json").arg(mc, ver);
        Net::getFile(QUrl(url), file, this, [this, c, file](bool ok, const QString &e2) {
            if (stale(c)) return;
            if (!ok) { fail(c, e2); return; }
            c->loader = Net::readJsonFile(file);
            plan(c);
        });
    });
}

// ---- Forge / NeoForge: run the official installer headlessly against the shared root ---------
void Installer::installForgeLike(CtxP c) {
    const QString L = c->inst.loader;
    const QString marker = m_cfg->dir("instances/" + c->inst.id) + "/loader-" + L + ".json";
    const QJsonObject mk = Net::readJsonFile(marker);
    if (!mk.isEmpty()) {
        const QString id = mk["id"].toString();
        const QJsonObject j = Net::readJsonFile(m_cfg->dataDir() + "/versions/" + id + "/" + id + ".json");
        if (!j.isEmpty()) { c->loader = j; plan(c); return; }
    }
    emit status(tr("Подбираю версию %1…").arg(Loaders::displayName(L)));
    const QString mc = c->inst.version;
    m_loaders->resolve(L, mc, [this, c, L, mc, marker](const QString &ver, const QString &err) {
        if (stale(c)) return;
        if (err == "none") { fail(c, tr("%1 не поддерживает Minecraft %2").arg(Loaders::displayName(L), mc)); return; }
        if (!err.isEmpty()) { fail(c, err); return; }

        const QString full = L == "forge" ? Loaders::forgeFull(mc, ver) : ver;
        const QString url = L == "forge"
            ? QStringLiteral("https://maven.minecraftforge.net/net/minecraftforge/forge/%1/forge-%1-installer.jar").arg(full)
            : QStringLiteral("https://maven.neoforged.net/releases/net/neoforged/neoforge/%1/neoforge-%1-installer.jar").arg(full);
        const QString jar = m_cfg->dir("installers") + "/" + L + "-" + full + "-installer.jar";

        // the installer needs the vanilla client jar + json under <root>/versions/<mc>/
        QList<DlJob> jobs;
        const QJsonObject client = c->base["downloads"].toObject()["client"].toObject();
        if (!client.isEmpty()) {
            DlJob j;
            j.url = QUrl(client["url"].toString());
            j.path = c->mcDir + "/" + mc + ".jar";
            j.sha1 = client["sha1"].toString();
            j.size = client["size"].toInteger();
            jobs << j;
        }
        DlJob ij;
        ij.url = QUrl(url);
        ij.path = jar;
        jobs << ij;
        emit status(tr("Скачиваю установщик %1…").arg(Loaders::displayName(L)));
        run(jobs, 0.0, 0.0, tr("Загрузка %1").arg(Loaders::displayName(L)), [this, c, jar, marker](bool ok, const QString &e) {
            if (stale(c)) return;
            if (!ok) { fail(c, e); return; }
            runInstaller(c, jar, marker);
        });
    });
}

void Installer::finishForge(CtxP c, const QString &id, const QString &marker) {
    const QJsonObject j = Net::readJsonFile(m_cfg->dataDir() + "/versions/" + id + "/" + id + ".json");
    if (j.isEmpty()) { fail(c, tr("Установщик не создал профиль версии “%1”").arg(id)); return; }
    Net::writeJsonFile(marker, {{"id", id}});
    c->loader = j;
    plan(c);
}

// Pre-1.13 Forge ships a ready version JSON + the universal jar inside the installer; nothing to execute.
bool Installer::installLegacyForge(CtxP c, const QString &jar, const QJsonObject &profile, const QString &marker) {
    QJsonObject vi = profile["versionInfo"].toObject();
    const QString id = vi["id"].toString();
    if (id.isEmpty()) return false;
    const QJsonObject inst = profile["install"].toObject();
    const QString forgeName = inst["path"].toString();
    const QString filePath = inst["filePath"].toString();

    QZipReader zr(jar);
    const QByteArray data = zr.fileData(filePath);
    QString key;
    const QString rel = mavenPath(forgeName, &key);
    if (data.isEmpty() || rel.isEmpty()) return false;
    const QString dst = m_cfg->dir("libraries") + "/" + rel;
    QDir().mkpath(QFileInfo(dst).path());
    QFile f(dst);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate)) return false;
    f.write(data);
    f.close();

    QJsonArray libs;
    for (const QJsonValue &lv : vi["libraries"].toArray()) {
        QJsonObject lib = lv.toObject();
        if (lib.contains("clientreq") && !lib["clientreq"].toBool()) continue;
        if (lib["name"].toString() == forgeName) lib["url"] = QString(); // already extracted above
        else if (lib.contains("url")) {
            QString u = lib["url"].toString();
            u.replace(QRegularExpression("^https?://files\\.minecraftforge\\.net/maven/?"), "https://maven.minecraftforge.net/");
            lib["url"] = u;
        }
        libs.append(lib);
    }
    vi["libraries"] = libs;
    vi.remove("inheritsFrom");
    Net::writeJsonFile(m_cfg->dataDir() + "/versions/" + id + "/" + id + ".json", vi);
    finishForge(c, id, marker);
    return true;
}

void Installer::runInstaller(CtxP c, const QString &jar, const QString &marker) {
    QZipReader zr(jar);
    const QJsonObject profile = QJsonDocument::fromJson(zr.fileData("install_profile.json")).object();
    if (profile.isEmpty()) { fail(c, tr("Установщик повреждён (нет install_profile.json)")); return; }

    if (profile.contains("versionInfo")) { // legacy format
        if (!installLegacyForge(c, jar, profile, marker)) fail(c, tr("Не удалось установить старый Forge"));
        return;
    }
    const QString versionId = profile["version"].toString();
    if (versionId.isEmpty()) { fail(c, tr("Неизвестный формат установщика")); return; }

    // the installer refuses to run without a launcher profile file
    const QString lp = m_cfg->dataDir() + "/launcher_profiles.json";
    if (!QFile::exists(lp)) Net::writeJsonFile(lp, {{"profiles", QJsonObject()}, {"version", 3}});

    const int major = c->base["javaVersion"].toObject()["majorVersion"].toInt(8);
    emit status(tr("Ищу Java %1 для установщика…").arg(major));
    m_java->find(major, m_cfg->javaPath(), [this, c, jar, marker, versionId, major](QString java, int) {
        if (stale(c)) return;
        auto go = [this, c, jar, marker, versionId](QString exe) {
            if (stale(c)) return;
            const bool neo = c->inst.loader == "neoforge";
            // flag spelling differs between Forge and NeoForge installers; try one, fall back to the other
            auto attempt = std::make_shared<std::function<void(int)>>();
            const QStringList flags = neo ? QStringList{"--install-client", "--installClient"}
                                          : QStringList{"--installClient", "--install-client"};
            *attempt = [=](int n) {
                m_proc = new QProcess(this);
                auto output = std::make_shared<QString>();
                m_proc->setProcessChannelMode(QProcess::MergedChannels);
                m_proc->setWorkingDirectory(m_cfg->dataDir());
                connect(m_proc, &QProcess::readyRead, this, [this, output] {
                    const QString t = QString::fromUtf8(m_proc->readAll());
                    *output += t;
                    if (output->size() > 20000) *output = output->right(10000);
                    emit log(t);
                });
                connect(m_proc, &QProcess::errorOccurred, this, [this, c](QProcess::ProcessError e) {
                    if (e != QProcess::FailedToStart || stale(c)) return;
                    m_proc->deleteLater();
                    m_proc = nullptr;
                    fail(c, tr("Не удалось запустить Java для установщика"));
                });
                connect(m_proc, &QProcess::finished, this,
                        [=](int code, QProcess::ExitStatus st) {
                            if (m_proc) { m_proc->deleteLater(); m_proc = nullptr; }
                            if (stale(c)) return;
                            if (code == 0 && st == QProcess::NormalExit) { finishForge(c, versionId, marker); return; }
                            const bool unknown = output->contains("Unknown option", Qt::CaseInsensitive) ||
                                                 output->contains("not a recognized option", Qt::CaseInsensitive) ||
                                                 output->contains("Unrecognized option", Qt::CaseInsensitive);
                            if (unknown && n + 1 < flags.size()) { (*attempt)(n + 1); return; }
                            fail(c, tr("Установщик %1 завершился с ошибкой (код %2). Подробности — в консоли.")
                                        .arg(Loaders::displayName(c->inst.loader)).arg(code));
                        });
                emit status(tr("Устанавливаю %1…").arg(Loaders::displayName(c->inst.loader)));
                emit log(QStringLiteral("> java -jar %1 %2 %3\n").arg(QFileInfo(jar).fileName(), flags[n], m_cfg->dataDir()));
                m_proc->start(exe, {"-jar", jar, flags[n], m_cfg->dataDir()});
            };
            (*attempt)(0);
        };
        if (!java.isEmpty()) { go(java); return; }
        emit status(tr("Скачиваю Java %1…").arg(major));
        m_java->install(major, [this, c, go](QString exe, QString err) {
            if (stale(c)) return;
            if (exe.isEmpty()) { fail(c, err); return; }
            go(exe);
        });
    });
}

void Installer::run(const QList<DlJob> &jobs, double from, double span, const QString &label,
                    std::function<void(bool, QString)> done) {
    if (jobs.isEmpty()) {
        emit progress(from + span);
        done(true, {});
        return;
    }
    m_dl = new Downloader(m_cfg->maxDownloads(), this);
    connect(m_dl, &Downloader::progress, this, [=](int d, int t) {
        emit progress(from + span * double(d) / double(qMax(1, t)));
        emit status(QStringLiteral("%1 (%2/%3)").arg(label).arg(d).arg(t));
    });
    connect(m_dl, &Downloader::finished, this, [=](bool ok, const QString &err) {
        if (m_dl) { m_dl->deleteLater(); m_dl = nullptr; }
        done(ok, err);
    });
    m_dl->start(jobs);
}

void Installer::plan(CtxP c) {
    QJsonObject m = c->base;
    QJsonArray libs = m["libraries"].toArray();
    if (!c->loader.isEmpty()) {
        m["mainClass"] = c->loader["mainClass"];
        for (const QJsonValue &v : c->loader["libraries"].toArray()) libs.append(v);
        QJsonObject args = m["arguments"].toObject();
        const QJsonObject largs = c->loader["arguments"].toObject();
        for (const char *k : {"game", "jvm"}) {
            QJsonArray a = args[k].toArray();
            for (const QJsonValue &v : largs[k].toArray()) a.append(v);
            args[k] = a;
        }
        m["arguments"] = args;
        if (c->loader.contains("minecraftArguments")) { // legacy Forge: replaces the vanilla argument string
            m["minecraftArguments"] = c->loader["minecraftArguments"];
            m.remove("arguments");
        }
    }
    c->merged = m;

    const QString libRoot = m_cfg->dir("libraries");
    QList<LibEntry> entries;
    QHash<QString, int> index;
    QList<DlJob> jobs;

    for (const QJsonValue &lv : libs) {
        const QJsonObject lib = lv.toObject();
        if (!allowed(lib["rules"].toArray())) continue;
        const QString name = lib["name"].toString();
        const QJsonObject dl = lib["downloads"].toObject();

        // old-style natives: classifier jar that gets extracted instead of put on the classpath
        if (lib.contains("natives")) {
            QString cls = lib["natives"].toObject()[Platform::osName()].toString();
            cls.replace("${arch}", Platform::is64() ? "64" : "32");
            const QJsonObject art = dl["classifiers"].toObject()[cls].toObject();
            if (!cls.isEmpty() && !art.isEmpty()) {
                NativeEntry n;
                n.path = libRoot + "/" + art["path"].toString();
                for (const QJsonValue &e : lib["extract"].toObject()["exclude"].toArray())
                    n.excludes << e.toString();
                c->natives << n;
                DlJob j;
                j.url = QUrl(art["url"].toString());
                j.path = n.path;
                j.sha1 = art["sha1"].toString();
                j.size = art["size"].toInteger();
                jobs << j;
            }
            if (!dl.contains("artifact")) continue;
        }

        LibEntry e;
        QString key;
        const QString mp = mavenPath(name, &key);
        e.key = key.isEmpty() ? name : key;
        if (dl.contains("artifact")) {
            const QJsonObject a = dl["artifact"].toObject();
            e.path = a["path"].toString();
            e.url = a["url"].toString();
            e.sha1 = a["sha1"].toString();
            e.size = a["size"].toInteger();
        } else {
            e.path = mp;
            QString baseUrl = lib["url"].toString(QStringLiteral("https://libraries.minecraft.net/"));
            if (!baseUrl.endsWith('/')) baseUrl += '/';
            e.url = baseUrl + mp;
            e.sha1 = lib["sha1"].toString();
            e.size = lib["size"].toInteger();
        }
        if (lib.contains("url") && lib["url"].toString().isEmpty() && !dl.contains("artifact")) e.url.clear();
        if (e.path.isEmpty()) continue;
        if (index.contains(e.key)) entries[index[e.key]] = e; // later (loader) wins
        else { index[e.key] = entries.size(); entries << e; }
    }

    QStringList cp;
    for (const LibEntry &e : entries) {
        const QString abs = libRoot + "/" + e.path;
        cp << abs;
        if (e.url.isEmpty()) continue;
        DlJob j;
        j.url = QUrl(e.url);
        j.path = abs;
        j.sha1 = e.sha1;
        j.size = e.size;
        jobs << j;
    }

    // client jar
    const QString id = c->inst.version;
    const QJsonObject client = c->base["downloads"].toObject()["client"].toObject();
    const QString jar = c->mcDir + "/" + id + ".jar";
    if (client.isEmpty()) { fail(c, tr("Version %1 has no client download").arg(id)); return; }
    {
        DlJob j;
        j.url = QUrl(client["url"].toString());
        j.path = jar;
        j.sha1 = client["sha1"].toString();
        j.size = client["size"].toInteger();
        jobs << j;
    }
    cp << jar;

    // asset index
    const QJsonObject ai = c->base["assetIndex"].toObject();
    c->p.assetIndexId = ai["id"].toString(c->base["assets"].toString("legacy"));
    c->p.assetsRoot = m_cfg->dir("assets");
    if (!ai.isEmpty()) {
        DlJob j;
        j.url = QUrl(ai["url"].toString());
        j.path = c->p.assetsRoot + "/indexes/" + c->p.assetIndexId + ".json";
        j.sha1 = ai["sha1"].toString();
        j.size = ai["size"].toInteger();
        jobs << j;
    }

    // log4j configuration (mitigates Log4Shell on old versions)
    const QJsonObject lc = c->base["logging"].toObject()["client"].toObject();
    if (!lc.isEmpty()) {
        const QJsonObject f = lc["file"].toObject();
        DlJob j;
        j.url = QUrl(f["url"].toString());
        j.path = c->p.assetsRoot + "/log_configs/" + f["id"].toString();
        j.sha1 = f["sha1"].toString();
        j.size = f["size"].toInteger();
        jobs << j;
        c->p.loggingArg = lc["argument"].toString().replace("${path}", j.path);
    }

    // launch metadata
    c->p.classpath = cp;
    c->p.mainClass = m["mainClass"].toString();
    c->p.versionName = c->loader.isEmpty() ? id : c->loader["id"].toString(id);
    c->p.versionType = m["type"].toString("release");
    c->p.javaMajor = m["javaVersion"].toObject()["majorVersion"].toInt(8);
    c->p.nativesDir = m_cfg->dir("meta/natives/" + id);
    c->p.gameAssets = c->p.assetsRoot + "/virtual/legacy";
    if (m.contains("arguments")) {
        const QJsonObject a = m["arguments"].toObject();
        c->p.jvmTemplates = flatten(a["jvm"].toArray());
        c->p.gameTemplates = flatten(a["game"].toArray());
    } else {
        c->p.jvmTemplates = {QStringLiteral("-Djava.library.path=${natives_directory}"),
                             QStringLiteral("-Dminecraft.launcher.brand=${launcher_name}"),
                             QStringLiteral("-Dminecraft.launcher.version=${launcher_version}"),
                             QStringLiteral("-cp"), QStringLiteral("${classpath}")};
        c->p.gameTemplates = m["minecraftArguments"].toString().split(' ', Qt::SkipEmptyParts);
    }

    emit status(tr("Downloading libraries…"));
    run(jobs, 0.0, 0.35, tr("Downloading libraries"), [this, c](bool ok, const QString &err) {
        if (stale(c)) return;
        if (!ok) { fail(c, err); return; }
        downloadAssets(c);
    });
}

void Installer::downloadAssets(CtxP c) {
    const QString idxPath = c->p.assetsRoot + "/indexes/" + c->p.assetIndexId + ".json";
    const QJsonObject idx = Net::readJsonFile(idxPath);
    const QJsonObject objs = idx["objects"].toObject();

    QList<DlJob> jobs;
    QSet<QString> seen;
    for (auto it = objs.begin(); it != objs.end(); ++it) {
        const QJsonObject o = it.value().toObject();
        const QString hash = o["hash"].toString();
        if (hash.size() < 2 || seen.contains(hash)) continue;
        seen.insert(hash);
        const QString pre = hash.left(2);
        DlJob j;
        j.url = QUrl("https://resources.download.minecraft.net/" + pre + "/" + hash);
        j.path = c->p.assetsRoot + "/objects/" + pre + "/" + hash;
        j.sha1 = hash;
        j.size = o["size"].toInteger();
        jobs << j;
    }
    run(jobs, 0.35, 0.60, tr("Downloading assets"), [this, c](bool ok, const QString &err) {
        if (stale(c)) return;
        if (!ok) { fail(c, err); return; }
        finalize(c);
    });
}

void Installer::finalize(CtxP c) {
    emit status(tr("Finishing up…"));

    // extract old-style natives (LWJGL 2 era). Modern versions ship natives as plain classpath jars.
    for (const NativeEntry &n : c->natives) {
        QZipReader zr(n.path);
        const auto infos = zr.fileInfoList();
        for (const auto &fi : infos) {
            if (!fi.isFile) continue;
            bool skip = false;
            for (const QString &ex : n.excludes)
                if (fi.filePath.startsWith(ex)) { skip = true; break; }
            if (skip) continue;
            const QString out = c->p.nativesDir + "/" + fi.filePath;
            if (QFile::exists(out)) continue;
            QDir().mkpath(QFileInfo(out).path());
            QFile f(out);
            if (f.open(QIODevice::WriteOnly)) f.write(zr.fileData(fi.filePath));
        }
    }

    // pre-1.7 assets are addressed by name, not by hash
    const QJsonObject idx = Net::readJsonFile(c->p.assetsRoot + "/indexes/" + c->p.assetIndexId + ".json");
    const bool virt = idx["virtual"].toBool();
    const bool toRes = idx["map_to_resources"].toBool();
    if (virt || toRes) {
        const QString gameDir = m_cfg->dir("instances/" + c->inst.id) + "/.minecraft";
        const QJsonObject objs = idx["objects"].toObject();
        for (auto it = objs.begin(); it != objs.end(); ++it) {
            const QString hash = it.value().toObject()["hash"].toString();
            const QString src = c->p.assetsRoot + "/objects/" + hash.left(2) + "/" + hash;
            for (const QString &dst : {virt ? c->p.gameAssets + "/" + it.key() : QString(),
                                       toRes ? gameDir + "/resources/" + it.key() : QString()}) {
                if (dst.isEmpty() || QFile::exists(dst)) continue;
                QDir().mkpath(QFileInfo(dst).path());
                QFile::copy(src, dst);
            }
        }
    }

    c->p.ok = true;
    emit progress(1.0);
    ++m_gen;
    emit finished(c->p);
}
