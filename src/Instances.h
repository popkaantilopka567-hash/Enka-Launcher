#pragma once
#include "Config.h"

#include <QAbstractListModel>
#include <QVariantMap>
#include <QVector>

struct Instance {
    QString id, name, version;
    QString loader = QStringLiteral("vanilla"); // "vanilla" | "fabric"
    int memoryMb = 0;                           // 0 = use global setting
    QString javaPath;                           // empty = use global / auto
    qint64 playtime = 0;                        // seconds
    qint64 lastPlayed = 0;                      // epoch seconds
    int color = 0;
};

class InstanceModel : public QAbstractListModel {
    Q_OBJECT
    Q_PROPERTY(int count READ rowCount NOTIFY countChanged)
    Q_PROPERTY(QString totalText READ totalText NOTIFY totalChanged)

public:
    enum Roles { IdRole = Qt::UserRole + 1, NameRole, VersionRole, LoaderRole, PlaytimeRole,
                 LastPlayedRole, ColorRole };

    explicit InstanceModel(Config *cfg, QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    Q_INVOKABLE QString create(const QString &name, const QString &version, const QString &loader);
    Q_INVOKABLE void remove(const QString &id);
    Q_INVOKABLE void update(const QString &id, const QString &name, int memoryMb, int color);
    Q_INVOKABLE QVariantMap get(const QString &id) const;
    Q_INVOKABLE QString firstId() const {
        for (const Instance &i : m_items) if (i.loader != "vanilla") return i.id;
        return m_items.isEmpty() ? QString() : m_items.first().id;
    }
    Q_INVOKABLE QString topId() const { return m_items.isEmpty() ? QString() : m_items.first().id; }
    Q_INVOKABLE QVariantList screenshots(const QString &id) const;
    Q_INVOKABLE void openScreenshotsFolder(const QString &id) const;
    Q_INVOKABLE void openPath(const QString &path) const;
    Q_INVOKABLE QString gameDir(const QString &id) const;
    Q_INVOKABLE void openFolder(const QString &id) const;
    Q_INVOKABLE static QString formatPlaytime(qint64 seconds);

    QString totalText() const;
    const Instance *find(const QString &id) const;
    void addPlaytime(const QString &id, qint64 seconds);

signals:
    void countChanged();
    void totalChanged();

private:
    int indexOf(const QString &id) const;
    void save(const Instance &i) const;
    QString instDir(const QString &id) const;

    Config *m_cfg;
    QVector<Instance> m_items;
};
