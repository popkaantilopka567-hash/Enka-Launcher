#include "Versions.h"
#include "Net.h"

VersionModel::VersionModel(Config *cfg, QObject *parent) : QAbstractListModel(parent), m_cfg(cfg) {
    // Show the cached manifest immediately, then refresh in the background.
    parse(Net::readJsonFile(m_cfg->dir("meta") + "/version_manifest_v2.json"));
    refresh();
}

int VersionModel::rowCount(const QModelIndex &p) const { return p.isValid() ? 0 : m_view.size(); }

QVariant VersionModel::data(const QModelIndex &index, int role) const {
    if (!index.isValid() || index.row() >= m_view.size())
        return {};
    const Entry &e = m_all[m_view[index.row()]];
    switch (role) {
    case IdRole: return e.id;
    case TypeRole: return e.type;
    case TimeRole: return e.time.left(10);
    }
    return {};
}

QHash<int, QByteArray> VersionModel::roleNames() const {
    return {{IdRole, "vid"}, {TypeRole, "vtype"}, {TimeRole, "released"}};
}

void VersionModel::setFilter(const QString &f) {
    if (f == m_filter) return;
    m_filter = f;
    rebuild();
    emit filterChanged();
}

void VersionModel::setSearch(const QString &s) {
    if (s == m_search) return;
    m_search = s;
    rebuild();
    emit filterChanged();
}

QString VersionModel::urlFor(const QString &id) const {
    for (const Entry &e : m_all)
        if (e.id == id) return e.url;
    return {};
}

void VersionModel::refresh() {
    m_loading = true;
    emit loadingChanged();
    Net::getJson(QUrl("https://piston-meta.mojang.com/mc/game/version_manifest_v2.json"), this,
                 [this](const QJsonDocument &doc, const QString &err) {
                     m_loading = false;
                     emit loadingChanged();
                     if (!err.isEmpty()) {
                         emit error(tr("Could not load version list: %1").arg(err));
                         return;
                     }
                     Net::writeJsonFile(m_cfg->dir("meta") + "/version_manifest_v2.json", doc.object());
                     parse(doc.object());
                 });
}

void VersionModel::parse(const QJsonObject &manifest) {
    m_all.clear();
    for (const QJsonValue &v : manifest.value("versions").toArray()) {
        const QJsonObject o = v.toObject();
        m_all.push_back({o["id"].toString(), o["type"].toString(), o["url"].toString(),
                         o["releaseTime"].toString()});
    }
    m_latest = manifest.value("latest").toObject().value("release").toString();
    rebuild();
    emit loaded();
}

void VersionModel::rebuild() {
    beginResetModel();
    m_view.clear();
    const QString q = m_search.trimmed();
    for (int i = 0; i < m_all.size(); ++i) {
        const Entry &e = m_all[i];
        const bool old = e.type.startsWith("old_");
        const bool typeOk = m_filter == "old" ? old : e.type == m_filter;
        if (!typeOk) continue;
        if (!q.isEmpty() && !e.id.contains(q, Qt::CaseInsensitive)) continue;
        m_view.push_back(i);
    }
    endResetModel();
}
