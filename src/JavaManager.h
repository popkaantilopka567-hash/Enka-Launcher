#pragma once
#include "Config.h"

#include <QObject>
#include <functional>

// Finds a suitable Java runtime (or downloads an Eclipse Temurin JRE).
class JavaManager : public QObject {
    Q_OBJECT
public:
    explicit JavaManager(Config *cfg, QObject *parent = nullptr);

    // Async. cb(path, major); path is empty when nothing suitable exists.
    void find(int required, const QString &userPath, std::function<void(QString, int)> cb);
    // Async. cb(path, error)
    void install(int major, std::function<void(QString, QString)> cb);

    static int probe(const QString &javaExe);

signals:
    void installProgress(double fraction);

private:
    QStringList candidates() const;
    Config *m_cfg;
};
