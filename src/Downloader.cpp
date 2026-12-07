#include "Downloader.h"
#include "Net.h"

#include <QCryptographicHash>
#include <QPointer>

Downloader::Downloader(int parallel, QObject *parent)
    : QObject(parent), m_parallel(qBound(1, parallel, 32)) {}

void Downloader::start(const QList<DlJob> &jobs) {
    m_queue = jobs;
    m_total = jobs.size();
    m_done = m_failed = m_active = 0;
    m_cancelled = m_finishedEmitted = false;
    m_error.clear();
    m_clock.start();
    QMetaObject::invokeMethod(this, &Downloader::pump, Qt::QueuedConnection);
}

void Downloader::cancel() {
    m_cancelled = true;
    m_queue.clear();
    const auto replies = m_replies;
    for (QNetworkReply *r : replies)
        r->abort();
}

bool Downloader::upToDate(const DlJob &j) {
    const QFileInfo fi(j.path);
    return fi.exists() && (j.size <= 0 || fi.size() == j.size);
}

void Downloader::emitProgress(bool force) {
    if (force || m_done == m_total || m_clock.elapsed() > 60) {
        m_clock.restart();
        emit progress(m_done, m_total);
    }
}

void Downloader::pump() {
    if (m_cancelled) return;
    while (m_active < m_parallel && !m_queue.isEmpty()) {
        DlJob j = m_queue.takeFirst();
        if (upToDate(j)) {
            ++m_done;
            emitProgress();
            continue;
        }
        begin(j);
    }
    if (m_active == 0 && m_queue.isEmpty() && !m_finishedEmitted) {
        m_finishedEmitted = true;
        emitProgress(true);
        emit finished(m_failed == 0, m_error);
    }
}

void Downloader::begin(DlJob j) {
    ++m_active;
    QDir().mkpath(QFileInfo(j.path).path());
    auto *file = new QFile(j.path + ".part");
    if (!file->open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        delete file;
        fail(j, QStringLiteral("cannot write ") + j.path);
        return;
    }
    QNetworkReply *r = Net::instance()->get(Net::request(j.url));
    m_replies.insert(r);
    connect(r, &QNetworkReply::readyRead, this, [r, file] { file->write(r->readAll()); });
    connect(r, &QNetworkReply::downloadProgress, this,
            [this](qint64 a, qint64 b) { emit bytesProgress(a, b); });
    connect(r, &QNetworkReply::finished, this, [this, r, file, j]() {
        m_replies.remove(r);
        file->write(r->readAll());
        file->close();
        delete file;
        bool ok = r->error() == QNetworkReply::NoError;
        QString err = r->errorString();
        r->deleteLater();

        const QString part = j.path + ".part";
        if (ok && !j.sha1.isEmpty()) {
            QFile f(part);
            if (f.open(QIODevice::ReadOnly)) {
                QCryptographicHash h(QCryptographicHash::Sha1);
                h.addData(&f);
                if (h.result().toHex() != j.sha1.toLower().toLatin1()) {
                    ok = false;
                    err = QStringLiteral("checksum mismatch");
                }
            }
        }
        if (ok) {
            QFile::remove(j.path);
            ok = QFile::rename(part, j.path);
            if (!ok) err = QStringLiteral("rename failed");
        } else {
            QFile::remove(part);
        }
        if (m_cancelled) {
            --m_active;
            return;
        }
        if (!ok) {
            fail(j, err);
            return;
        }
        --m_active;
        ++m_done;
        emitProgress();
        pump();
    });
}

void Downloader::fail(DlJob j, const QString &error) {
    --m_active;
    if (m_cancelled) return;
    if (++j.tries < 3) {
        m_queue.prepend(j);
    } else {
        ++m_failed;
        ++m_done;
        m_error = j.url.toString() + ": " + error;
        emitProgress();
    }
    pump();
}
