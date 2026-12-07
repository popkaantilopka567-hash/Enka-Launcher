#include "Loaders.h"
#include "Net.h"

#include <QRegularExpression>

QString Loaders::displayName(const QString &l) {
    if (l == "fabric") return QStringLiteral("Fabric");
    if (l == "quilt") return QStringLiteral("Quilt");
    if (l == "forge") return QStringLiteral("Forge");
    if (l == "neoforge") return QStringLiteral("NeoForge");
    return QStringLiteral("Vanilla");
}

QString Loaders::forgeFull(const QString &mc, const QString &fv) {
    static const QStringList suffixed = {"1.7.10", "1.8.9", "1.9.4"};
    return mc + "-" + fv + (suffixed.contains(mc) ? "-" + mc : QString());
}

void Loaders::check(const QString &loader, const QString &mc) {
    const int gen = ++m_gen;
    m_resolved.clear();
    if (loader == "vanilla" || loader.isEmpty() || mc.isEmpty()) {
        m_state = "ok";
        emit changed();
        return;
    }
    m_state = "checking";
    emit changed();
    resolve(loader, mc, [this, gen](const QString &v, const QString &err) {
        if (gen != m_gen) return;
        m_resolved = v;
        m_state = err.isEmpty() ? "ok" : (err == "none" ? "none" : "error");
        emit changed();
    });
}

static bool isStable(const QString &v) {
    const QString l = v.toLower();
    return !(l.contains("beta") || l.contains("alpha") || l.contains("snapshot") || l.contains("rc")
             || l.contains("pre"));
}

void Loaders::resolve(const QString &loader, const QString &mc, Cb cb) {
    if (loader == "fabric" || loader == "quilt") {
        const QString url = loader == "fabric" ? "https://meta.fabricmc.net/v2/versions/loader/" + mc
                                               : "https://meta.quiltmc.org/v3/versions/loader/" + mc;
        Net::getJson(QUrl(url), this, [cb, loader](const QJsonDocument &doc, const QString &err) {
            if (!err.isEmpty()) {
                // the meta servers answer 400/404 for unsupported versions
                cb({}, err.contains("400") || err.contains("404") || err.contains("Bad Request") ||
                           err.contains("not found", Qt::CaseInsensitive) ? QStringLiteral("none") : err);
                return;
            }
            const QJsonArray list = doc.array();
            QString first, stable;
            for (const QJsonValue &v : list) {
                const QString ver = v.toObject()["loader"].toObject()["version"].toString();
                if (ver.isEmpty()) continue;
                if (first.isEmpty()) first = ver;
                const bool st = loader == "fabric" ? v.toObject()["loader"].toObject()["stable"].toBool(true)
                                                   : !ver.contains('-');
                if (st) { stable = ver; break; }
            }
            const QString pick = stable.isEmpty() ? first : stable;
            if (pick.isEmpty()) cb({}, QStringLiteral("none")); else cb(pick, {});
        });
        return;
    }

    if (loader == "forge") {
        Net::getJson(QUrl("https://files.minecraftforge.net/net/minecraftforge/forge/promotions_slim.json"), this,
                     [cb, mc](const QJsonDocument &doc, const QString &err) {
                         if (!err.isEmpty()) { cb({}, err); return; }
                         const QJsonObject promos = doc.object()["promos"].toObject();
                         QString v = promos[mc + "-recommended"].toString();
                         if (v.isEmpty()) v = promos[mc + "-latest"].toString();
                         if (v.isEmpty()) cb({}, QStringLiteral("none")); else cb(v, {});
                     });
        return;
    }

    if (loader == "neoforge") {
        // NeoForge versions: MC 1.21.1 -> 21.1.x ; MC 1.21 -> 21.0.x ; new year-based MC "26.1[.n]" -> "26.1[.n]."
        QStringList prefixes;
        static const QRegularExpression oldScheme(QStringLiteral("^1\\.(\\d+)(?:\\.(\\d+))?$"));
        static const QRegularExpression newScheme(QStringLiteral("^(\\d{2})\\.(\\d+)(?:\\.(\\d+))?$"));
        const auto mo = oldScheme.match(mc);
        const auto mn = newScheme.match(mc);
        if (mo.hasMatch()) {
            prefixes << mo.captured(1) + "." + (mo.captured(2).isEmpty() ? "0" : mo.captured(2)) + ".";
        } else if (mn.hasMatch()) {
            prefixes << mc + ".";
            if (mn.captured(3).isEmpty()) prefixes << mc + ".0.";
        } else {
            cb({}, QStringLiteral("none"));
            return;
        }
        Net::getJson(QUrl("https://maven.neoforged.net/api/maven/versions/releases/net/neoforged/neoforge"), this,
                     [cb, prefixes, mc](const QJsonDocument &doc, const QString &err) {
                         if (!err.isEmpty()) { cb({}, err); return; }
                         QString latestStable, latestAny;
                         for (const QJsonValue &v : doc.object()["versions"].toArray()) { // ascending order
                             const QString ver = v.toString();
                             bool match = false;
                             for (const QString &p : prefixes) if (ver.startsWith(p)) { match = true; break; }
                             if (!match) continue;
                             latestAny = ver;
                             if (isStable(ver)) latestStable = ver;
                         }
                         const QString pick = latestStable.isEmpty() ? latestAny : latestStable;
                         if (pick.isEmpty()) cb({}, QStringLiteral("none")); else cb(pick, {});
                     });
        return;
    }
    cb({}, QStringLiteral("none"));
}
