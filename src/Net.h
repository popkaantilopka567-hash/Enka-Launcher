#pragma once
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>

// One shared QNetworkAccessManager + tiny helpers.
namespace Net {

inline QNetworkAccessManager *&instance() {
    static QNetworkAccessManager *p = nullptr;
    return p;
}
inline void init(QObject *parent) { instance() = new QNetworkAccessManager(parent); }

inline QNetworkRequest request(const QUrl &url) {
    QNetworkRequest r(url);
    r.setHeader(QNetworkRequest::UserAgentHeader, "EnkaLauncher/1.0");
    r.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
                   QNetworkRequest::NoLessSafeRedirectPolicy);
    r.setTransferTimeout(30000);
    return r;
}

// cb(QJsonDocument doc, QString error)
template <class F> void getJson(const QUrl &url, QObject *ctx, F cb) {
    QNetworkReply *r = instance()->get(request(url));
    QObject::connect(r, &QNetworkReply::finished, ctx, [r, cb]() {
        QJsonDocument doc;
        QString err;
        if (r->error() != QNetworkReply::NoError) {
            err = r->errorString();
        } else {
            QJsonParseError pe;
            doc = QJsonDocument::fromJson(r->readAll(), &pe);
            if (pe.error != QJsonParseError::NoError)
                err = pe.errorString();
        }
        r->deleteLater();
        cb(doc, err);
    });
}

// Small files only (kept in memory). cb(bool ok, QString error)
template <class F> void getFile(const QUrl &url, const QString &path, QObject *ctx, F cb) {
    QNetworkReply *r = instance()->get(request(url));
    QObject::connect(r, &QNetworkReply::finished, ctx, [r, path, cb]() {
        bool ok = false;
        QString err;
        if (r->error() != QNetworkReply::NoError) {
            err = r->errorString();
        } else {
            QDir().mkpath(QFileInfo(path).path());
            QFile f(path);
            if (f.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
                f.write(r->readAll());
                ok = true;
            } else {
                err = QStringLiteral("Cannot write ") + path;
            }
        }
        r->deleteLater();
        cb(ok, err);
    });
}

inline QJsonObject readJsonFile(const QString &path) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly))
        return {};
    return QJsonDocument::fromJson(f.readAll()).object();
}

inline bool writeJsonFile(const QString &path, const QJsonObject &o) {
    QDir().mkpath(QFileInfo(path).path());
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate))
        return false;
    f.write(QJsonDocument(o).toJson(QJsonDocument::Indented));
    return true;
}

} // namespace Net
