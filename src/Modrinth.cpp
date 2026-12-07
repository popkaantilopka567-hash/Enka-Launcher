#include "Modrinth.h"
#include "Net.h"

#include <QDesktopServices>
#include <QDir>
#include <QRegularExpression>
#include <QUrl>

static const QString kApi = QStringLiteral("https://api.modrinth.com/v2");

static QStringList loadersFor(const QString &l) {
    if (l == "quilt") return {"quilt", "fabric"}; // Quilt runs Fabric mods
    return {l};
}

struct ModsModel::InstallCtx {
    QString modsDir, mc;
    QStringList loaders;
    QSet<QString> visited;
    QList<DlJob> jobs;
    QStringList errors;
    int pending = 0;
};

ModsModel::ModsModel(Config *cfg, InstanceModel *instances, QObject *parent)
    : QAbstractListModel(parent), m_cfg(cfg), m_instances(instances) {}

int ModsModel::rowCount(const QModelIndex &p) const { return p.isValid() ? 0 : m_hits.size(); }

QVariant ModsModel::data(const QModelIndex &index, int role) const {
    if (!index.isValid() || index.row() >= m_hits.size()) return {};
    const Hit &h = m_hits[index.row()];
    switch (role) {
    case PidRole: return h.pid;
    case TitleRole: return h.title;
    case DescRole: return h.desc;
    case IconRole: return h.icon;
    case DownloadsRole: return h.downloads;
    case AuthorRole: return h.author;
    }
    return {};
}

QHash<int, QByteArray> ModsModel::roleNames() const {
    return {{PidRole, "pid"}, {TitleRole, "title"}, {DescRole, "desc"},
            {IconRole, "icon"}, {DownloadsRole, "downloads"}, {AuthorRole, "author"}};
}

QString ModsModel::modsDir(const QString &id) const {
    const QString d = m_instances->gameDir(id) + "/mods";
    QDir().mkpath(d);
    return d;
}

static QString enc(const QString &s) { return QString::fromLatin1(QUrl::toPercentEncoding(s)); }

void ModsModel::search(const QString &text, const QString &instanceId) {
    const Instance *inst = m_instances->find(instanceId);
    if (!inst) return;
    if (inst->loader == "vanilla") {
        emit message(tr("В Vanilla-сборках моды не работают. Создайте сборку с Fabric, Quilt, Forge или NeoForge."), true);
        return;
    }
    QJsonArray facets;
    facets.append(QJsonArray{QStringLiteral("project_type:mod")});
    facets.append(QJsonArray{"versions:" + inst->version});
    QJsonArray cats;
    for (const QString &l : loadersFor(inst->loader)) cats.append("categories:" + l);
    facets.append(cats);
    const QString facetStr = QString::fromUtf8(QJsonDocument(facets).toJson(QJsonDocument::Compact));
    const QString q = QStringLiteral("query=%1&limit=30&index=%2&facets=%3")
                          .arg(enc(text.trimmed()), text.trimmed().isEmpty() ? "downloads" : "relevance", enc(facetStr));
    QUrl url(kApi + "/search");
    url.setQuery(q, QUrl::TolerantMode);

    const int rid = ++m_requestId;
    m_loading = true;
    emit loadingChanged();
    Net::getJson(url, this, [this, rid](const QJsonDocument &doc, const QString &err) {
        if (rid != m_requestId) return;
        m_loading = false;
        emit loadingChanged();
        if (!err.isEmpty()) {
            emit message(tr("Ошибка поиска Modrinth: %1").arg(err), true);
            return;
        }
        beginResetModel();
        m_hits.clear();
        for (const QJsonValue &v : doc.object()["hits"].toArray()) {
            const QJsonObject o = v.toObject();
            m_hits.push_back({o["project_id"].toString(), o["title"].toString(),
                              o["description"].toString(), o["icon_url"].toString(),
                              o["author"].toString(), o["downloads"].toInteger()});
        }
        endResetModel();
    });
}

void ModsModel::install(const QString &projectId, const QString &instanceId) {
    const Instance *inst = m_instances->find(instanceId);
    if (!inst || m_installing) return;
    auto c = CtxP::create();
    c->modsDir = modsDir(instanceId);
    c->mc = inst->version;
    c->loaders = loadersFor(inst->loader);
    m_installing = true;
    emit loadingChanged();
    resolve(c, projectId, 0);
}

void ModsModel::resolve(const CtxP &c, const QString &projectId, int depth) {
    if (c->visited.contains(projectId)) return;
    c->visited.insert(projectId);
    ++c->pending;
    const QString url = QStringLiteral("%1/project/%2/version?game_versions=%3&loaders=%4")
                            .arg(kApi, projectId, enc(QStringLiteral("[\"%1\"]").arg(c->mc)),
                                 enc(QString::fromUtf8(QJsonDocument(QJsonArray::fromStringList(c->loaders)).toJson(QJsonDocument::Compact))));
    Net::getJson(QUrl(url), this, [this, c, depth](const QJsonDocument &doc, const QString &err) {
        if (!err.isEmpty()) {
            c->errors << err;
        } else {
            const QJsonArray versions = doc.array();
            QJsonObject pick;
            for (const QJsonValue &v : versions)
                if (v.toObject()["version_type"].toString() == "release") { pick = v.toObject(); break; }
            if (pick.isEmpty() && !versions.isEmpty()) pick = versions[0].toObject();
            if (pick.isEmpty()) {
                c->errors << tr("нет подходящей версии для %1").arg(c->mc);
            } else {
                const QJsonArray files = pick["files"].toArray();
                QJsonObject file = files.isEmpty() ? QJsonObject() : files[0].toObject();
                for (const QJsonValue &f : files)
                    if (f.toObject()["primary"].toBool()) { file = f.toObject(); break; }
                if (!file.isEmpty()) {
                    DlJob j;
                    j.url = QUrl(file["url"].toString());
                    j.path = c->modsDir + "/" + file["filename"].toString();
                    j.sha1 = file["hashes"].toObject()["sha1"].toString();
                    j.size = file["size"].toInteger();
                    c->jobs << j;
                }
                if (depth < 4) {
                    for (const QJsonValue &d : pick["dependencies"].toArray()) {
                        const QJsonObject o = d.toObject();
                        if (o["dependency_type"].toString() == "required" && !o["project_id"].toString().isEmpty())
                            resolve(c, o["project_id"].toString(), depth + 1);
                    }
                }
            }
        }
        if (--c->pending == 0) finishInstall(c);
    });
}

void ModsModel::finishInstall(const CtxP &c) {
    if (c->jobs.isEmpty()) {
        m_installing = false;
        emit loadingChanged();
        emit message(c->errors.isEmpty() ? tr("Нечего устанавливать.") : tr("Не удалось установить: %1").arg(c->errors.first()), true);
        return;
    }
    auto *dl = new Downloader(4, this);
    const int n = c->jobs.size();
    connect(dl, &Downloader::finished, this, [this, dl, n](bool ok, const QString &err) {
        dl->deleteLater();
        m_installing = false;
        emit loadingChanged();
        emit installedChanged();
        if (ok) emit message(n == 1 ? tr("Мод установлен.") : tr("Установлено файлов: %1 (с зависимостями).").arg(n), false);
        else emit message(tr("Ошибка загрузки: %1").arg(err), true);
    });
    dl->start(c->jobs);
}

QVariantList ModsModel::installed(const QString &instanceId) const {
    QVariantList out;
    if (instanceId.isEmpty()) return out;
    const QDir d(modsDir(instanceId));
    for (const QFileInfo &fi : d.entryInfoList({"*.jar", "*.jar.disabled"}, QDir::Files, QDir::Name | QDir::IgnoreCase)) {
        const bool on = !fi.fileName().endsWith(".disabled");
        QString name = fi.fileName();
        name.remove(QRegularExpression("(\\.jar)?(\\.disabled)?$"));
        out << QVariantMap{{"file", fi.fileName()}, {"name", name}, {"enabled", on},
                           {"sizeKb", int(fi.size() / 1024)}};
    }
    return out;
}

void ModsModel::setEnabled(const QString &instanceId, const QString &file, bool enabled) {
    const QString dir = modsDir(instanceId);
    QString to = file;
    if (enabled) to.remove(QRegularExpression("\\.disabled$"));
    else if (!to.endsWith(".disabled")) to += ".disabled";
    QFile::rename(dir + "/" + file, dir + "/" + to);
    emit installedChanged();
}

void ModsModel::remove(const QString &instanceId, const QString &file) {
    QFile::remove(modsDir(instanceId) + "/" + file);
    emit installedChanged();
}

void ModsModel::openFolder(const QString &instanceId) const {
    QDesktopServices::openUrl(QUrl::fromLocalFile(modsDir(instanceId)));
}
