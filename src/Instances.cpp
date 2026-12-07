#include "Instances.h"
#include "Net.h"

#include <QDateTime>
#include <QDesktopServices>
#include <QDir>
#include <QRandomGenerator>
#include <QRegularExpression>
#include <QUrl>
#include <algorithm>

InstanceModel::InstanceModel(Config *cfg, QObject *parent) : QAbstractListModel(parent), m_cfg(cfg) {
    const QDir root(m_cfg->dir("instances"));
    for (const QString &d : root.entryList(QDir::Dirs | QDir::NoDotAndDotDot)) {
        const QJsonObject o = Net::readJsonFile(root.filePath(d) + "/instance.json");
        if (o.isEmpty()) continue;
        Instance i;
        i.id = d;
        i.name = o["name"].toString(d);
        i.version = o["version"].toString();
        i.loader = o["loader"].toString("vanilla");
        i.memoryMb = o["memoryMb"].toInt();
        i.javaPath = o["javaPath"].toString();
        i.playtime = o["playtime"].toInteger();
        i.lastPlayed = o["lastPlayed"].toInteger();
        i.color = o["color"].toInt();
        m_items.push_back(i);
    }
    std::sort(m_items.begin(), m_items.end(), [](const Instance &a, const Instance &b) {
        return a.lastPlayed != b.lastPlayed ? a.lastPlayed > b.lastPlayed
                                            : a.name.toLower() < b.name.toLower();
    });
}

int InstanceModel::rowCount(const QModelIndex &p) const { return p.isValid() ? 0 : m_items.size(); }

QVariant InstanceModel::data(const QModelIndex &index, int role) const {
    if (!index.isValid() || index.row() >= m_items.size()) return {};
    const Instance &i = m_items[index.row()];
    switch (role) {
    case IdRole: return i.id;
    case NameRole: return i.name;
    case VersionRole: return i.version;
    case LoaderRole: return i.loader;
    case PlaytimeRole: return i.playtime;
    case LastPlayedRole: return i.lastPlayed;
    case ColorRole: return i.color;
    }
    return {};
}

QHash<int, QByteArray> InstanceModel::roleNames() const {
    return {{IdRole, "iid"}, {NameRole, "name"}, {VersionRole, "version"}, {LoaderRole, "loader"},
            {PlaytimeRole, "playtime"}, {LastPlayedRole, "lastPlayed"}, {ColorRole, "colorIdx"}};
}

QString InstanceModel::instDir(const QString &id) const { return m_cfg->dir("instances/" + id); }

int InstanceModel::indexOf(const QString &id) const {
    for (int i = 0; i < m_items.size(); ++i)
        if (m_items[i].id == id) return i;
    return -1;
}

const Instance *InstanceModel::find(const QString &id) const {
    const int i = indexOf(id);
    return i < 0 ? nullptr : &m_items[i];
}

void InstanceModel::save(const Instance &i) const {
    QJsonObject o;
    o["name"] = i.name;
    o["version"] = i.version;
    o["loader"] = i.loader;
    o["memoryMb"] = i.memoryMb;
    o["javaPath"] = i.javaPath;
    o["playtime"] = i.playtime;
    o["lastPlayed"] = i.lastPlayed;
    o["color"] = i.color;
    Net::writeJsonFile(instDir(i.id) + "/instance.json", o);
}

QString InstanceModel::create(const QString &name, const QString &version, const QString &loader) {
    Instance i;
    QString slug = name.toLower();
    slug.replace(QRegularExpression("[^a-z0-9]+"), "-");
    slug = slug.left(24);
    if (slug.isEmpty() || slug == "-") slug = "instance";
    i.id = slug + "-" + QString::number(QRandomGenerator::global()->bounded(0x1000, 0xffff), 16);
    i.name = name.trimmed().isEmpty() ? version : name.trimmed();
    i.version = version;
    i.loader = loader;
    i.color = m_items.size() % 8;
    QDir().mkpath(instDir(i.id) + "/.minecraft");
    save(i);
    beginInsertRows({}, 0, 0);
    m_items.prepend(i);
    endInsertRows();
    emit countChanged();
    emit totalChanged();
    return i.id;
}

void InstanceModel::remove(const QString &id) {
    const int r = indexOf(id);
    if (r < 0) return;
    beginRemoveRows({}, r, r);
    m_items.removeAt(r);
    endRemoveRows();
    QDir(instDir(id)).removeRecursively();
    emit countChanged();
    emit totalChanged();
}

void InstanceModel::update(const QString &id, const QString &name, int memoryMb, int color) {
    const int r = indexOf(id);
    if (r < 0) return;
    Instance &i = m_items[r];
    if (!name.trimmed().isEmpty()) i.name = name.trimmed();
    i.memoryMb = memoryMb;
    i.color = color;
    save(i);
    emit dataChanged(index(r), index(r));
}

QVariantMap InstanceModel::get(const QString &id) const {
    const Instance *i = find(id);
    if (!i) return {};
    return {{"id", i->id}, {"name", i->name}, {"version", i->version}, {"loader", i->loader},
            {"memoryMb", i->memoryMb}, {"color", i->color}};
}

QString InstanceModel::gameDir(const QString &id) const {
    const QString d = instDir(id) + "/.minecraft";
    QDir().mkpath(d);
    return d;
}

void InstanceModel::openFolder(const QString &id) const {
    QDesktopServices::openUrl(QUrl::fromLocalFile(gameDir(id)));
}

void InstanceModel::addPlaytime(const QString &id, qint64 seconds) {
    const int r = indexOf(id);
    if (r < 0) return;
    Instance &i = m_items[r];
    i.playtime += seconds;
    i.lastPlayed = QDateTime::currentSecsSinceEpoch();
    save(i);
    emit dataChanged(index(r), index(r));
    emit totalChanged();
}

QString InstanceModel::formatPlaytime(qint64 s) {
    if (s < 60) return s == 0 ? QStringLiteral("Не запускалась") : QStringLiteral("< 1 мин");
    const qint64 m = s / 60, h = m / 60;
    return h > 0 ? QString("%1 ч %2 мин").arg(h).arg(m % 60) : QString("%1 мин").arg(m);
}

QString InstanceModel::totalText() const {
    qint64 s = 0;
    for (const Instance &i : m_items) s += i.playtime;
    const qint64 m = s / 60, h = m / 60, d = h / 24;
    return QString("%1д %2ч %3м").arg(d).arg(h % 24).arg(m % 60);
}

QVariantList InstanceModel::screenshots(const QString &id) const {
    QVariantList out;
    const QDir d(gameDir(id) + "/screenshots");
    const auto files = d.entryInfoList({"*.png", "*.jpg", "*.jpeg"}, QDir::Files, QDir::Time);
    for (const QFileInfo &fi : files) {
        out << QVariantMap{{"file", fi.absoluteFilePath()},
                           {"url", QUrl::fromLocalFile(fi.absoluteFilePath()).toString()},
                           {"name", fi.completeBaseName()}};
        if (out.size() >= 300) break;
    }
    return out;
}

void InstanceModel::openScreenshotsFolder(const QString &id) const {
    const QString d = gameDir(id) + "/screenshots";
    QDir().mkpath(d);
    QDesktopServices::openUrl(QUrl::fromLocalFile(d));
}

void InstanceModel::openPath(const QString &path) const {
    QDesktopServices::openUrl(QUrl::fromLocalFile(path));
}
