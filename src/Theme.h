#pragma once
#include "Config.h"

#include <QColor>
#include <QObject>
#include <QStringList>

// Colour palette for the mesh gradient and UI chrome. Follows Config::theme.
class Theme : public QObject {
    Q_OBJECT
    Q_PROPERTY(QColor base MEMBER m_base NOTIFY changed)
    Q_PROPERTY(QColor c0 MEMBER m_c0 NOTIFY changed)
    Q_PROPERTY(QColor c1 MEMBER m_c1 NOTIFY changed)
    Q_PROPERTY(QColor c2 MEMBER m_c2 NOTIFY changed)
    Q_PROPERTY(QColor c3 MEMBER m_c3 NOTIFY changed)
    Q_PROPERTY(QColor accent MEMBER m_accent NOTIFY changed)

    Q_PROPERTY(QColor text MEMBER m_text CONSTANT)
    Q_PROPERTY(QColor dim MEMBER m_dim CONSTANT)
    Q_PROPERTY(QColor glass MEMBER m_glass CONSTANT)
    Q_PROPERTY(QColor stroke MEMBER m_stroke CONSTANT)
    Q_PROPERTY(QColor danger MEMBER m_danger CONSTANT)
    Q_PROPERTY(QString head MEMBER m_head CONSTANT)
    Q_PROPERTY(QStringList names READ names CONSTANT)

public:
    explicit Theme(Config *cfg, QObject *parent = nullptr) : QObject(parent) {
        apply(cfg->theme());
        connect(cfg, &Config::changed, this, [this, cfg] { apply(cfg->theme()); });
    }

    void setHeadFamily(const QString &f) { m_head = f; }

    QStringList names() const {
        QStringList n;
        for (const auto &p : kPresets)
            n << QString::fromLatin1(p.name);
        return n;
    }

    // Swatch colour i (0..2) of preset `theme`, for the settings chips
    Q_INVOKABLE QColor swatch(int theme, int i) const {
        const Preset &p = kPresets[qBound(0, theme, int(std::size(kPresets)) - 1)];
        const char *c[] = {p.c0, p.c1, p.c2};
        return QColor(QString::fromLatin1(c[qBound(0, i, 2)]));
    }

signals:
    void changed();

private:
    struct Preset {
        const char *name, *base, *c0, *c1, *c2, *c3, *accent;
    };
    static constexpr Preset kPresets[] = {
        {"Aurora", "#07070d", "#6d28d9", "#0ea5a4", "#ec4899", "#2563eb", "#b9a2ff"},
        {"Sunset", "#0d0707", "#f97316", "#db2777", "#7c3aed", "#eab308", "#ffb27a"},
        {"Ocean",  "#050a12", "#0284c7", "#06b6d4", "#4f46e5", "#10b981", "#6fe3ff"},
        {"Forest", "#050b07", "#16a34a", "#0d9488", "#84cc16", "#0e7490", "#9be79f"},
    };

    void apply(int idx) {
        const Preset &p = kPresets[qBound(0, idx, int(std::size(kPresets)) - 1)];
        m_base = QColor(QString::fromLatin1(p.base));
        m_c0 = QColor(QString::fromLatin1(p.c0));
        m_c1 = QColor(QString::fromLatin1(p.c1));
        m_c2 = QColor(QString::fromLatin1(p.c2));
        m_c3 = QColor(QString::fromLatin1(p.c3));
        m_accent = QColor(QString::fromLatin1(p.accent));
        emit changed();
    }

    QString m_head;
    QColor m_base, m_c0, m_c1, m_c2, m_c3, m_accent;
    QColor m_text{244, 244, 250};
    QColor m_dim{244, 244, 250, 150};
    QColor m_glass{10, 10, 18, 92};
    QColor m_stroke{255, 255, 255, 30};
    QColor m_danger{255, 120, 130};
};
