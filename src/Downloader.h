#pragma once
#include <QElapsedTimer>
#include <QList>
#include <QObject>
#include <QSet>
#include <QUrl>

struct DlJob {
    QUrl url;
    QString path;
    QString sha1;     // optional, verified after download
    qint64 size = 0;  // optional; an existing file of this size counts as up to date
    int tries = 0;
};

class QNetworkReply;

// Parallel, retrying file downloader. Existing files with a matching size are skipped.
class Downloader : public QObject {
    Q_OBJECT
public:
    explicit Downloader(int parallel, QObject *parent = nullptr);

    void start(const QList<DlJob> &jobs);
    void cancel();

signals:
    void progress(int done, int total);
    void bytesProgress(qint64 received, qint64 total); // latest running transfer
    void finished(bool ok, const QString &error);

private:
    void pump();
    void begin(DlJob job);
    void fail(DlJob job, const QString &error);
    void emitProgress(bool force = false);
    static bool upToDate(const DlJob &j);

    QList<DlJob> m_queue;
    QSet<QNetworkReply *> m_replies;
    QElapsedTimer m_clock;
    QString m_error;
    int m_parallel;
    int m_active = 0, m_done = 0, m_total = 0, m_failed = 0;
    bool m_cancelled = false, m_finishedEmitted = false;
};
