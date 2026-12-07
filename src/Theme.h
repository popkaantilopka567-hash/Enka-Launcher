#pragma once
#include "Config.h"

#include <QColor>
#include <QObject>
#include <QStringList>

// Palette. The background is an image; non-default themes recolour it in the shader (tint)
// and change the accent colour used by buttons, chips and gradient headings.
class Theme : public QObject {
    Q_OBJECT
    Q_PROPERTY(QColor accent MEMBER m_accent NOTIFY changed)
    Q_PROPERTY(QColor accent2 MEMBER m_accent2 NOTIFY changed)
    Q_PROPERTY(QColor tint MEMBER m_tint NOTIFY changed)
    Q_PROPERTY(qreal tintAmount MEMBER m_tintAmount NOTIFY changed)

    Q_PROPERTY(QString head MEMBER m_head CONSTANT)
    Q_PROPERTY(QColor text MEMBER m_text CONSTANT)
    Q_PROPERTY(QColor dim MEMBER m_dim CONSTANT)
    Q_PROPERTY(QColor frame MEMBER m_frame CONSTANT)
    Q_PROPERTY(QColor panel MEMBER m_panel CONSTANT)
    Q_PROPERTY(QColor glass MEMBER m_glass CONSTANT)
    Q_PROPERTY(QColor stroke MEMBER m_stroke CONSTANT)
    Q_PROPERTY(QColor danger MEMBER m_danger CONSTANT)
    Q_PROPERTY(QStringList names READ names CONSTANT)

public:
    explicit Theme(Config *cfg, QObject *parent = nullptr) : QObject(parent) {
        apply(cfg->theme());
        connect(cfg, &Config::changed, this, [this, cfg] { apply(cfg->theme()); });
    }

    void setHeadFamily(const QString &f) { m_head = f; }

    QStringList names() const {
        QStringList n;
        for (const auto &p : kPresets) n << QString::fromUtf8(p.name);
        return n;
    }
    Q_INVOKABLE QColor swatch(int i) const { return QColor(QString::fromLatin1(kPresets[clampIdx(i)].accent)); }
    // pastel colours of instance tiles
    Q_INVOKABLE QColor tile(int i) const {
        static const char *c[] = {"#cdd3dc", "#ecbdd0", "#bfbdee", "#bde6d6", "#f1d8b0", "#b9dcef", "#e7c4ec", "#d3e8b4"};
        return QColor(QString::fromLatin1(c[((i % 8) + 8) % 8]));
    }

signals:
    void changed();

private:
    struct Preset { const char *name, *accent, *tint; double amount; };
    static constexpr Preset kPresets[] = {
        {"Сирень", "#eab5d8", "#000000", 0.0},
        {"Закат",  "#ffb27a", "#d9602b", 0.85},
        {"Океан",  "#7fd6ff", "#2b7fd9", 0.85},
        {"Лес",    "#9be79f", "#2bbf6a", 0.85},
    };
    static int clampIdx(int i) { return qBound(0, i, int(std::size(kPresets)) - 1); }

    void apply(int idx) {
        const Preset &p = kPresets[clampIdx(idx)];
        m_accent = QColor(QString::fromLatin1(p.accent));
        m_accent2 = QColor::fromHsvF(m_accent.hsvHueF(), m_accent.hsvSaturationF() * 0.35, 1.0);
        m_tint = QColor(QString::fromLatin1(p.tint));
        m_tintAmount = p.amount;
        emit changed();
    }

    QString m_head;
    QColor m_accent, m_accent2, m_tint;
    qreal m_tintAmount = 0;
    QColor m_text{244, 244, 250};
    QColor m_dim{244, 244, 250, 140};
    QColor m_frame{5, 9, 9};
    QColor m_panel{3, 6, 6};
    QColor m_glass{255, 255, 255, 14};
    QColor m_stroke{255, 255, 255, 26};
    QColor m_danger{255, 120, 130};
};
