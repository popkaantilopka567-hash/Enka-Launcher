#include "Accounts.h"
#include "Net.h"

#include <QCryptographicHash>
#include <QDateTime>
#include <QDesktopServices>
#include <QRegularExpression>
#include <QUrl>
#include <QUuid>

namespace {

const char *kScope = "XboxLive.signin offline_access";
const char *kTenant = "https://login.microsoftonline.com/consumers/oauth2/v2.0/";

QString offlineUuid(const QString &name) {
    QByteArray h = QCryptographicHash::hash(("OfflinePlayer:" + name).toUtf8(), QCryptographicHash::Md5);
    h[6] = char((h[6] & 0x0f) | 0x30);
    h[8] = char((h[8] & 0x3f) | 0x80);
    return QUuid::fromRfc4122(h).toString(QUuid::Id128);
}

QString xstsError(qint64 code) {
    switch (code) {
    case 2148916233: return QObject::tr("У этой учётной записи Microsoft нет профиля Xbox. Создайте его на xbox.com.");
    case 2148916235: return QObject::tr("Xbox Live недоступен в вашей стране.");
    case 2148916236:
    case 2148916237: return QObject::tr("Для аккаунта требуется подтверждение возраста на xbox.com.");
    case 2148916238: return QObject::tr("Детский аккаунт: добавьте его в семейную группу Microsoft и разрешите онлайн-игру.");
    }
    return QObject::tr("Ошибка XSTS (%1).").arg(code);
}

} // namespace

AccountManager::AccountManager(Config *cfg, QObject *parent) : QAbstractListModel(parent), m_cfg(cfg) {
    m_poll.setSingleShot(true);
    connect(&m_poll, &QTimer::timeout, this, &AccountManager::pollToken);
    connect(cfg, &Config::changed, this, &AccountManager::clientIdChanged);
    load();
}

// ---------------------------------------------------------------- model

int AccountManager::rowCount(const QModelIndex &p) const { return p.isValid() ? 0 : m_items.size(); }

QVariant AccountManager::data(const QModelIndex &index, int role) const {
    if (!index.isValid() || index.row() >= m_items.size()) return {};
    const Account &a = m_items[index.row()];
    switch (role) {
    case IdRole: return a.id;
    case NameRole: return a.name;
    case TypeRole: return a.type;
    case ActiveRole: return a.id == m_active;
    case SkinRole: return a.skin;
    }
    return {};
}

QHash<int, QByteArray> AccountManager::roleNames() const {
    return {{IdRole, "aid"}, {NameRole, "name"}, {TypeRole, "type"}, {ActiveRole, "active"}, {SkinRole, "skin"}};
}

int AccountManager::indexOf(const QString &id) const {
    for (int i = 0; i < m_items.size(); ++i)
        if (m_items[i].id == id) return i;
    return -1;
}

const Account *AccountManager::active() const {
    const int i = indexOf(m_active);
    return i < 0 ? nullptr : &m_items[i];
}

QString AccountManager::activeName() const { const Account *a = active(); return a ? a->name : QString(); }
QString AccountManager::activeType() const { const Account *a = active(); return a ? a->type : QString(); }

void AccountManager::setClientId(const QString &v) { m_cfg->setMsClientId(v); }

// ---------------------------------------------------------------- storage

void AccountManager::load() {
    const QJsonObject o = Net::readJsonFile(m_cfg->dataDir() + "/accounts.json");
    for (const QJsonValue &v : o["accounts"].toArray()) {
        const QJsonObject a = v.toObject();
        Account acc;
        acc.id = a["id"].toString();
        acc.name = a["name"].toString();
        acc.type = a["type"].toString("offline");
        acc.refreshToken = a["refreshToken"].toString();
        acc.mcToken = a["mcToken"].toString();
        acc.skin = a["skin"].toString();
        acc.mcExpires = a["mcExpires"].toInteger();
        if (!acc.id.isEmpty()) m_items.push_back(acc);
    }
    m_active = o["active"].toString();
    if (m_items.isEmpty()) {
        // first run: start with an offline player so the launcher is usable immediately
        Account a;
        a.name = m_cfg->username().isEmpty() ? QStringLiteral("Player") : m_cfg->username();
        a.id = offlineUuid(a.name);
        a.type = "offline";
        m_items.push_back(a);
        m_active = a.id;
        save();
    }
    if (indexOf(m_active) < 0) m_active = m_items.first().id;
}

void AccountManager::save() const {
    QJsonArray arr;
    for (const Account &a : m_items) {
        QJsonObject o;
        o["id"] = a.id;
        o["name"] = a.name;
        o["type"] = a.type;
        o["refreshToken"] = a.refreshToken;
        o["mcToken"] = a.mcToken;
        o["skin"] = a.skin;
        o["mcExpires"] = a.mcExpires;
        arr.append(o);
    }
    Net::writeJsonFile(m_cfg->dataDir() + "/accounts.json", {{"active", m_active}, {"accounts", arr}});
}

void AccountManager::upsert(const Account &a, bool makeActive) {
    const int i = indexOf(a.id);
    if (i >= 0) {
        m_items[i] = a;
        emit dataChanged(index(i), index(i));
    } else {
        beginInsertRows({}, m_items.size(), m_items.size());
        m_items.push_back(a);
        endInsertRows();
    }
    if (makeActive) m_active = a.id;
    save();
    emit activeChanged();
    emit dataChanged(index(0), index(m_items.size() - 1));
}

QString AccountManager::addOffline(const QString &nameIn) {
    QString name = nameIn.trimmed();
    static const QRegularExpression ok(QStringLiteral("^[A-Za-z0-9_]{3,16}$"));
    if (!ok.match(name).hasMatch()) return tr("Ник: 3–16 символов, латиница, цифры и _");
    Account a;
    a.name = name;
    a.id = offlineUuid(name);
    a.type = "offline";
    if (indexOf(a.id) >= 0) return tr("Такой аккаунт уже есть");
    upsert(a, true);
    return {};
}

void AccountManager::remove(const QString &id) {
    const int r = indexOf(id);
    if (r < 0 || m_items.size() <= 1) return; // keep at least one account
    beginRemoveRows({}, r, r);
    m_items.removeAt(r);
    endRemoveRows();
    if (m_active == id) m_active = m_items.first().id;
    save();
    emit activeChanged();
    emit dataChanged(index(0), index(m_items.size() - 1));
}

void AccountManager::setActive(const QString &id) {
    if (indexOf(id) < 0 || id == m_active) return;
    m_active = id;
    save();
    emit activeChanged();
    emit dataChanged(index(0), index(m_items.size() - 1));
}

// ---------------------------------------------------------------- Microsoft login

void AccountManager::setLoginState(const QString &s, const QString &err) {
    m_state = s;
    m_error = err;
    if (s == "idle") { m_userCode.clear(); m_verifyUrl.clear(); m_deviceCode.clear(); m_poll.stop(); }
    emit loginChanged();
}

void AccountManager::openVerifyPage() const {
    if (!m_verifyUrl.isEmpty()) QDesktopServices::openUrl(QUrl(m_verifyUrl));
}

void AccountManager::cancelLogin() {
    ++m_loginGen;
    setLoginState("idle");
}

void AccountManager::startLogin() {
    if (m_state != "idle") return;
    if (clientId().isEmpty()) {
        setLoginState("idle", tr("Сначала вставьте Application (client) ID вашего Azure-приложения (см. ниже)."));
        return;
    }
    const int gen = ++m_loginGen;
    setLoginState("working");
    Net::postForm(QUrl(QString::fromLatin1(kTenant) + "devicecode"),
                  {{"client_id", clientId()}, {"scope", kScope}}, this,
                  [this, gen](int st, const QJsonObject &o, const QString &ne) {
                      if (gen != m_loginGen) return;
                      if (st != 200 || !o.contains("device_code")) {
                          const QString d = o["error_description"].toString();
                          setLoginState("idle", !ne.isEmpty() ? tr("Нет связи с Microsoft: %1").arg(ne)
                                                              : tr("Microsoft отклонил запрос: %1").arg(d.left(220)));
                          return;
                      }
                      m_deviceCode = o["device_code"].toString();
                      m_userCode = o["user_code"].toString();
                      m_verifyUrl = o["verification_uri"].toString(QStringLiteral("https://www.microsoft.com/link"));
                      m_interval = qMax(3, o["interval"].toInt(5));
                      m_deadline = QDateTime::currentSecsSinceEpoch() + o["expires_in"].toInt(900);
                      setLoginState("code");
                      QDesktopServices::openUrl(QUrl(m_verifyUrl));
                      m_poll.start(m_interval * 1000);
                  });
}

void AccountManager::pollToken() {
    if (m_state != "code") return;
    if (QDateTime::currentSecsSinceEpoch() > m_deadline) {
        setLoginState("idle", tr("Код истёк. Начните вход заново."));
        return;
    }
    const int gen = m_loginGen;
    Net::postForm(QUrl(QString::fromLatin1(kTenant) + "token"),
                  {{"grant_type", "urn:ietf:params:oauth:grant-type:device_code"},
                   {"client_id", clientId()},
                   {"device_code", m_deviceCode}},
                  this, [this, gen](int st, const QJsonObject &o, const QString &ne) {
                      if (gen != m_loginGen) return;
                      if (st == 200 && o.contains("access_token")) {
                          finishLogin(o["access_token"].toString(), o["refresh_token"].toString());
                          return;
                      }
                      const QString e = o["error"].toString();
                      if (e == "authorization_pending" || (st == 0 && !ne.isEmpty())) {
                          m_poll.start(m_interval * 1000);
                      } else if (e == "slow_down") {
                          m_interval += 5;
                          m_poll.start(m_interval * 1000);
                      } else if (e == "authorization_declined") {
                          setLoginState("idle", tr("Вход отклонён."));
                      } else if (e == "expired_token") {
                          setLoginState("idle", tr("Код истёк. Начните вход заново."));
                      } else {
                          setLoginState("idle", tr("Ошибка входа: %1").arg(o["error_description"].toString(e).left(240)));
                      }
                  });
}

void AccountManager::finishLogin(const QString &msAccess, const QString &msRefresh) {
    const int gen = m_loginGen;
    setLoginState("working");
    xboxChain(msAccess, [this, gen, msRefresh](bool ok, const QString &err, const Account &acc) {
        if (gen != m_loginGen) return;
        if (!ok) { setLoginState("idle", err); return; }
        Account a = acc;
        a.refreshToken = msRefresh;
        upsert(a, true);
        setLoginState("idle");
    });
}

// Microsoft access token -> Xbox Live -> XSTS -> Minecraft token -> profile.
void AccountManager::xboxChain(const QString &msAccess, const Done &done) {
    const QJsonObject xblBody{
        {"Properties", QJsonObject{{"AuthMethod", "RPS"}, {"SiteName", "user.auth.xboxlive.com"},
                                   {"RpsTicket", "d=" + msAccess}}},
        {"RelyingParty", "http://auth.xboxlive.com"},
        {"TokenType", "JWT"}};
    Net::postJson(QUrl("https://user.auth.xboxlive.com/user/authenticate"), xblBody, this,
        [this, done](int st, const QJsonObject &o, const QString &ne) {
            if (st != 200) {
                done(false, ne.isEmpty() ? tr("Xbox Live вернул ошибку %1").arg(st) : ne, {});
                return;
            }
            const QString xbl = o["Token"].toString();
            const QString uhs = o["DisplayClaims"].toObject()["xui"].toArray().at(0).toObject()["uhs"].toString();
            const QJsonObject xstsBody{
                {"Properties", QJsonObject{{"SandboxId", "RETAIL"}, {"UserTokens", QJsonArray{xbl}}}},
                {"RelyingParty", "rp://api.minecraftservices.com/"},
                {"TokenType", "JWT"}};
            Net::postJson(QUrl("https://xsts.auth.xboxlive.com/xsts/authorize"), xstsBody, this,
                [this, done, uhs](int st2, const QJsonObject &o2, const QString &ne2) {
                    if (st2 != 200) {
                        done(false, o2.contains("XErr") ? xstsError(o2["XErr"].toVariant().toLongLong())
                                                        : (ne2.isEmpty() ? tr("XSTS вернул ошибку %1").arg(st2) : ne2), {});
                        return;
                    }
                    const QString xsts = o2["Token"].toString();
                    Net::postJson(QUrl("https://api.minecraftservices.com/authentication/login_with_xbox"),
                        {{"identityToken", "XBL3.0 x=" + uhs + ";" + xsts}}, this,
                        [this, done](int st3, const QJsonObject &o3, const QString &ne3) {
                            if (st3 == 403) {
                                done(false, tr("Mojang не одобрил это Azure-приложение (Invalid app registration). "
                                               "Подайте заявку: aka.ms/AppRegInfo"), {});
                                return;
                            }
                            if (st3 != 200 || !o3.contains("access_token")) {
                                done(false, ne3.isEmpty() ? tr("Minecraft Services вернул ошибку %1").arg(st3) : ne3, {});
                                return;
                            }
                            const QString mcToken = o3["access_token"].toString();
                            const qint64 exp = QDateTime::currentSecsSinceEpoch() + o3["expires_in"].toInt(86400);
                            Net::getBearer(QUrl("https://api.minecraftservices.com/minecraft/profile"), mcToken, this,
                                [done, mcToken, exp](int st4, const QJsonObject &p, const QString &ne4) {
                                    if (st4 == 404) {
                                        done(false, QObject::tr("На этом аккаунте нет Minecraft: Java Edition."), {});
                                        return;
                                    }
                                    if (st4 != 200 || p["id"].toString().isEmpty()) {
                                        done(false, ne4.isEmpty() ? QObject::tr("Не удалось получить профиль (%1)").arg(st4) : ne4, {});
                                        return;
                                    }
                                    Account a;
                                    a.id = p["id"].toString();
                                    a.name = p["name"].toString();
                                    a.type = "microsoft";
                                    a.mcToken = mcToken;
                                    a.mcExpires = exp;
                                    for (const QJsonValue &s : p["skins"].toArray()) {
                                        const QJsonObject so = s.toObject();
                                        if (so["state"].toString() == "ACTIVE") { a.skin = so["url"].toString(); break; }
                                    }
                                    done(true, {}, a);
                                });
                        });
                });
        });
}

void AccountManager::refresh(const Account &acc, const Done &done) {
    if (acc.refreshToken.isEmpty() || clientId().isEmpty()) {
        done(false, tr("Сессия истекла. Войдите в аккаунт Microsoft заново."), {});
        return;
    }
    Net::postForm(QUrl(QString::fromLatin1(kTenant) + "token"),
                  {{"grant_type", "refresh_token"}, {"client_id", clientId()},
                   {"refresh_token", acc.refreshToken}, {"scope", kScope}},
                  this, [this, acc, done](int st, const QJsonObject &o, const QString &ne) {
                      if (st != 200 || !o.contains("access_token")) {
                          done(false, ne.isEmpty() ? tr("Сессия истекла. Войдите в аккаунт Microsoft заново.") : ne, {});
                          return;
                      }
                      const QString newRefresh = o["refresh_token"].toString(acc.refreshToken);
                      xboxChain(o["access_token"].toString(), [done, newRefresh](bool ok, const QString &err, const Account &fresh) {
                          Account a = fresh;
                          a.refreshToken = newRefresh;
                          done(ok, err, a);
                      });
                  });
}

void AccountManager::prepareLaunch(std::function<void(const AuthInfo &)> cb) {
    const Account *a = active();
    AuthInfo info;
    if (!a) {
        info.error = tr("Нет выбранного аккаунта");
        cb(info);
        return;
    }
    if (a->type != "microsoft") {
        info.ok = true;
        info.name = a->name;
        info.uuid = a->id;
        cb(info);
        return;
    }
    auto ready = [](const Account &acc) {
        AuthInfo i;
        i.ok = true;
        i.name = acc.name;
        i.uuid = acc.id;
        i.token = acc.mcToken;
        i.userType = QStringLiteral("msa");
        return i;
    };
    if (a->mcExpires > QDateTime::currentSecsSinceEpoch() + 120 && !a->mcToken.isEmpty()) {
        cb(ready(*a));
        return;
    }
    const Account old = *a;
    refresh(old, [this, cb, ready, old](bool ok, const QString &err, const Account &fresh) {
        if (!ok) {
            AuthInfo i;
            i.error = err;
            cb(i);
            return;
        }
        upsert(fresh, true);
        cb(ready(fresh));
    });
}
