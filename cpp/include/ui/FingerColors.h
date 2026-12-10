#pragma once

#include "application/KeyboardLayout.h"

#include <QColor>
#include <QPointF>
#include <QPolygonF>

#include <cmath>

namespace typing::ui {

/// One colour per finger zone, shared by the on-screen keyboard and the hands diagram so they always agree.
inline QColor fingerColor(application::Finger finger) {
    switch (finger) {
        case application::Finger::Pinky: return QColor("#B07AA1");
        case application::Finger::Ring: return QColor("#4E79A7");
        case application::Finger::Middle: return QColor("#59A14F");
        case application::Finger::Index: return QColor("#EDC948");
        case application::Finger::Thumb: return QColor("#9C755F");
    }
    return Qt::transparent;
}

inline const char *fingerWord(application::Finger finger) {
    switch (finger) {
        case application::Finger::Pinky: return "pinky";
        case application::Finger::Ring: return "ring finger";
        case application::Finger::Middle: return "middle finger";
        case application::Finger::Index: return "index finger";
        case application::Finger::Thumb: return "thumb";
    }
    return "finger";
}

/// A five-pointed star polygon centred on `center`.
inline QPolygonF starShape(const QPointF &center, qreal radius) {
    QPolygonF polygon;
    for (int i = 0; i < 10; ++i) {
        const qreal angle = -M_PI / 2.0 + i * M_PI / 5.0;
        const qreal r = (i % 2 == 0) ? radius : radius * 0.45;
        polygon << QPointF(center.x() + r * std::cos(angle), center.y() + r * std::sin(angle));
    }
    return polygon;
}

}  // namespace typing::ui
