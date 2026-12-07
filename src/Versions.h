#pragma once
#include "Config.h"

#include <QAbstractListModel>
#include <QVector>

// Mojang version manifest, filtered by type and search text.
class VersionModel : public QAbstractListModel {
    Q_OBJECT
    Q_PROPERTY(QString filter READ filter WRITE setFilter NOTIFY filterChanged)
    Q_PROPERTY(QString search READ search WRITE setSearch NOTIFY filterChanged)
    Q_PROPERTY(bool loading READ loading NOTIFY loadingChanged)
    Q_PROPERTY(QString latestRelease READ latestRelease NOTIFY loaded)

public:
    enum Roles { IdRole = Qt::UserRole + 1, TypeRole, TimeRole };

    explicit VersionModel(Config *cfg, QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    QString filter() const { return m_filter; }
    QString search() const { return m_search; }
    bool loading() const { return m_loading; }
    QString latestRelease() const { return m_latest; }
    void setFilter(const QString &f);
    void setSearch(const QString &s);

    Q_INVOKABLE void refresh();
    QString urlFor(const QString &id) const;

signals:
    void filterChanged();
    void loadingChanged();
    void loaded();
    void error(const QString &message);

private:
    struct Entry { QString id, type, url, time; };
    void parse(const QJsonObject &manifest);
    void rebuild();

    Config *m_cfg;
    QVector<Entry> m_all;
    QVector<int> m_view;
    QString m_filter = QStringLiteral("release");
    QString m_search;
    QString m_latest;
    bool m_loading = false;
};
