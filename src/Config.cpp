#include "Config.h"
#include "Net.h"

#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDesktopServices>
#include <QDir>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QUrl>
#include <QUuid>

Config::Config(QObject *parent) : QObject(parent) {
    // "portable.txt" next to the executable => keep all data beside it
    const QString appDir = QCoreApplication::applicationDirPath();
    m_dataDir = QFile::exists(appDir + "/portable.txt")
                    ? appDir + "/data"
                    : QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(m_dataDir);

    m_saveTimer.setSingleShot(true);
    m_saveTimer.setInterval(400);
    connect(&m_saveTimer, &QTimer::timeout, this, [this] { save(); });
    load();
}

QString Config::dir(const QString &sub) const {
    const QString p = m_dataDir + "/" + sub;
    QDir().mkpath(p);
    return p;
}

void Config::openDataDir() const {
    QDesktopServices::openUrl(QUrl::fromLocalFile(m_dataDir));
}

QString Config::uuid() const {
    // Same algorithm as vanilla offline mode: md5("OfflinePlayer:" + name), version 3
    QByteArray h = QCryptographicHash::hash(("OfflinePlayer:" + m_username).toUtf8(),
                                            QCryptographicHash::Md5);
    h[6] = char((h[6] & 0x0f) | 0x30);
    h[8] = char((h[8] & 0x3f) | 0x80);
    return QUuid::fromRfc4122(h).toString(QUuid::Id128);
}

void Config::load() {
    const QJsonObject o = Net::readJsonFile(m_dataDir + "/config.json");
    m_username = o.value("username").toString(m_username);
    m_javaPath = o.value("javaPath").toString();
    m_memoryMb = o.value("memoryMb").toInt(m_memoryMb);
    m_theme = o.value("theme").toInt(0);
    m_animations = o.value("animations").toBool(true);
    m_bgImage = o.value("bgImage").toBool(true);
    m_msClientId = o.value("msClientId").toString();
    m_maxDownloads = o.value("maxDownloads").toInt(8);
}

void Config::save() const {
    QJsonObject o;
    o["username"] = m_username;
    o["javaPath"] = m_javaPath;
    o["memoryMb"] = m_memoryMb;
    o["theme"] = m_theme;
    o["animations"] = m_animations;
    o["bgImage"] = m_bgImage;
    o["msClientId"] = m_msClientId;
    o["maxDownloads"] = m_maxDownloads;
    Net::writeJsonFile(m_dataDir + "/config.json", o);
}

void Config::touch() {
    emit changed();
    m_saveTimer.start();
}

void Config::setUsername(const QString &v) {
    // Minecraft names: 3-16 chars of [A-Za-z0-9_]; keep it lenient while typing
    QString n = v;
    n.remove(QRegularExpression("[^A-Za-z0-9_]"));
    n = n.left(16);
    if (n == m_username)
        return;
    m_username = n;
    touch();
}
void Config::setJavaPath(const QString &v) {
    if (v == m_javaPath) return;
    m_javaPath = v;
    touch();
}
void Config::setMemoryMb(int v) {
    v = qBound(512, v, 65536);
    if (v == m_memoryMb) return;
    m_memoryMb = v;
    touch();
}
void Config::setTheme(int v) {
    if (v == m_theme) return;
    m_theme = v;
    touch();
}
void Config::setAnimations(bool v) {
    if (v == m_animations) return;
    m_animations = v;
    touch();
}
void Config::setMsClientId(const QString &v) {
    const QString t = v.trimmed();
    if (t == m_msClientId) return;
    m_msClientId = t;
    touch();
}
void Config::setBgImage(bool v) {
    if (v == m_bgImage) return;
    m_bgImage = v;
    touch();
}
void Config::setMaxDownloads(int v) {
    v = qBound(1, v, 16);
    if (v == m_maxDownloads) return;
    m_maxDownloads = v;
    touch();
}
