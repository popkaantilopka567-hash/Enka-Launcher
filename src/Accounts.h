#pragma once
#include "Config.h"

#include <QAbstractListModel>
#include <QTimer>
#include <functional>

struct Account {
    QString id;            // profile UUID without dashes
    QString name;
    QString type;          // "microsoft" | "offline"
    QString refreshToken;  // Microsoft refresh token
    QString mcToken;       // Minecraft access token
    QString skin;          // skin texture URL (for the avatar)
    qint64 mcExpires = 0;  // epoch seconds
};

// What the game needs to start with the selected account.
struct AuthInfo {
    bool ok = false;
    QString error;
    QString name, uuid, token = QStringLiteral("0"), userType = QStringLiteral("legacy");
};

// Offline + official Microsoft accounts.
// Microsoft sign-in: OAuth2 device-code flow -> Xbox Live -> XSTS -> Minecraft services.
// Needs an Azure "public client" application ID that Mojang has approved (https://aka.ms/AppRegInfo).
class AccountManager : public QAbstractListModel {
    Q_OBJECT
    Q_PROPERTY(QString activeId READ activeId NOTIFY activeChanged)
    Q_PROPERTY(QString activeName READ activeName NOTIFY activeChanged)
    Q_PROPERTY(QString activeType READ activeType NOTIFY activeChanged)
    Q_PROPERTY(QString loginState READ loginState NOTIFY loginChanged) // idle | code | working
    Q_PROPERTY(QString userCode READ userCode NOTIFY loginChanged)
    Q_PROPERTY(QString verifyUrl READ verifyUrl NOTIFY loginChanged)
    Q_PROPERTY(QString loginError READ loginError NOTIFY loginChanged)
    Q_PROPERTY(QString clientId READ clientId WRITE setClientId NOTIFY clientIdChanged)

public:
    enum Roles { IdRole = Qt::UserRole + 1, NameRole, TypeRole, ActiveRole, SkinRole };

    explicit AccountManager(Config *cfg, QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    QString activeId() const { return m_active; }
    QString activeName() const;
    QString activeType() const;
    QString loginState() const { return m_state; }
    QString userCode() const { return m_userCode; }
    QString verifyUrl() const { return m_verifyUrl; }
    QString loginError() const { return m_error; }
    QString clientId() const { return m_cfg->msClientId(); }
    void setClientId(const QString &v);

    Q_INVOKABLE void startLogin();
    Q_INVOKABLE void cancelLogin();
    Q_INVOKABLE void openVerifyPage() const;
    Q_INVOKABLE QString addOffline(const QString &name); // returns an error text or ""
    Q_INVOKABLE void remove(const QString &id);
    Q_INVOKABLE void setActive(const QString &id);

    // Refreshes tokens when needed and hands the game its credentials.
    void prepareLaunch(std::function<void(const AuthInfo &)> cb);

signals:
    void activeChanged();
    void loginChanged();
    void clientIdChanged();

private:
    using Done = std::function<void(bool ok, const QString &error, const Account &acc)>;

    int indexOf(const QString &id) const;
    const Account *active() const;
    void load();
    void save() const;
    void upsert(const Account &a, bool makeActive);
    void setLoginState(const QString &s, const QString &err = {});
    void pollToken();
    void finishLogin(const QString &msAccess, const QString &msRefresh);
    void xboxChain(const QString &msAccess, const Done &done);
    void refresh(const Account &acc, const Done &done);

    Config *m_cfg;
    QVector<Account> m_items;
    QString m_active;

    QString m_state = QStringLiteral("idle"), m_userCode, m_verifyUrl, m_error, m_deviceCode;
    int m_interval = 5;
    qint64 m_deadline = 0;
    int m_loginGen = 0;
    QTimer m_poll;
};
