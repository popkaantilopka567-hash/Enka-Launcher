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

// cb(int httpStatus, QJsonObject body, QString networkError). The body is parsed even for HTTP errors.
template <class F>
void send(QNetworkReply *rep, QObject *ctx, F cb) {
    QObject::connect(rep, &QNetworkReply::finished, ctx, [rep, cb]() {
        const int st = rep->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        const QJsonObject o = QJsonDocument::fromJson(rep->readAll()).object();
        const QString err = (rep->error() != QNetworkReply::NoError && st == 0) ? rep->errorString() : QString();
        rep->deleteLater();
        cb(st, o, err);
    });
}

template <class F>
void postJson(const QUrl &url, const QJsonObject &body, QObject *ctx, F cb) {
    QNetworkRequest r = request(url);
    r.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    r.setRawHeader("Accept", "application/json");
    send(instance()->post(r, QJsonDocument(body).toJson(QJsonDocument::Compact)), ctx, cb);
}

template <class F>
void postForm(const QUrl &url, const QList<QPair<QString, QString>> &fields, QObject *ctx, F cb) {
    QByteArray data;
    for (const auto &f : fields) {
        if (!data.isEmpty()) data += '&';
        data += f.first.toUtf8() + '=' + QUrl::toPercentEncoding(f.second);
    }
    QNetworkRequest r = request(url);
    r.setHeader(QNetworkRequest::ContentTypeHeader, "application/x-www-form-urlencoded");
    r.setRawHeader("Accept", "application/json");
    send(instance()->post(r, data), ctx, cb);
}

template <class F>
void getBearer(const QUrl &url, const QString &token, QObject *ctx, F cb) {
    QNetworkRequest r = request(url);
    r.setRawHeader("Authorization", "Bearer " + token.toUtf8());
    r.setRawHeader("Accept", "application/json");
    send(instance()->get(r), ctx, cb);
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
