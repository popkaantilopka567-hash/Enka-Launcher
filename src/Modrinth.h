#pragma once
#include "Config.h"
#include "Instances.h"

#include <QAbstractListModel>
#include <QJsonArray>
#include <QSharedPointer>
#include <QSet>
#include <QVariantList>
#include <QVector>

#include "Downloader.h"

// Modrinth search results + one-click install (with required dependencies).
class ModsModel : public QAbstractListModel {
    Q_OBJECT
    Q_PROPERTY(bool loading READ loading NOTIFY loadingChanged)
    Q_PROPERTY(bool installing READ installing NOTIFY loadingChanged)

public:
    enum Roles { PidRole = Qt::UserRole + 1, TitleRole, DescRole, IconRole, DownloadsRole, AuthorRole };

    ModsModel(Config *cfg, InstanceModel *instances, QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    bool loading() const { return m_loading; }
    bool installing() const { return m_installing; }

    Q_INVOKABLE void search(const QString &text, const QString &instanceId);
    Q_INVOKABLE void install(const QString &projectId, const QString &instanceId);
    Q_INVOKABLE QVariantList installed(const QString &instanceId) const;
    Q_INVOKABLE void setEnabled(const QString &instanceId, const QString &file, bool enabled);
    Q_INVOKABLE void remove(const QString &instanceId, const QString &file);
    Q_INVOKABLE void openFolder(const QString &instanceId) const;

signals:
    void loadingChanged();
    void installedChanged();
    void message(const QString &text, bool isError);

private:
    struct Hit { QString pid, title, desc, icon, author; qint64 downloads = 0; };
    struct InstallCtx;
    using CtxP = QSharedPointer<InstallCtx>;
    void resolve(const CtxP &c, const QString &projectId, int depth);
    void finishInstall(const CtxP &c);
    QString modsDir(const QString &instanceId) const;

    Config *m_cfg;
    InstanceModel *m_instances;
    QVector<Hit> m_hits;
    int m_requestId = 0;
    bool m_loading = false, m_installing = false;
};
