#include "ui/LessonListDelegate.h"

#include "ui/Theme.h"

#include <QFontMetrics>
#include <QPainter>
#include <QPainterPath>
#include <QPolygonF>

#include <cmath>

namespace typing::ui {
namespace {

QPolygonF starPolygon(const QPointF &center, qreal radius) {
    QPolygonF polygon;
    for (int i = 0; i < 10; ++i) {
        const qreal angle = -M_PI / 2.0 + i * M_PI / 5.0;
        const qreal r = (i % 2 == 0) ? radius : radius * 0.45;
        polygon << QPointF(center.x() + r * std::cos(angle), center.y() + r * std::sin(angle));
    }
    return polygon;
}

int headerHeight(const QFontMetrics &fm) { return fm.height() + fm.height() / 2; }
int rowHeight(const QFontMetrics &fm) { return fm.height() * 2 + fm.height() / 2 + 8; }

}  // namespace

QSize LessonListDelegate::sizeHint(const QStyleOptionViewItem &option, const QModelIndex &index) const {
    const QFontMetrics fm(option.font);
    int height = rowHeight(fm);
    if (!index.data(ChapterRole).toString().isEmpty()) {
        height += headerHeight(fm);
    }
    return {option.rect.width(), height};
}

void LessonListDelegate::paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const {
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing);

    const QFontMetrics fm(option.font);
    const QPalette &pal = option.palette;
    const auto tokens = theme::fromPalette(pal);
    const QString chapter = index.data(ChapterRole).toString();
    const int state = index.data(StateRole).toInt();
    const int stars = index.data(StarsRole).toInt();
    const bool selected = option.state & QStyle::State_Selected;
    const bool focused = option.state & QStyle::State_HasFocus;

    QRect area = option.rect;
    if (!chapter.isEmpty()) {
        QFont headingFont = option.font;
        headingFont.setBold(true);
        painter->setFont(headingFont);
        painter->setPen(pal.color(QPalette::Text));
        const QRect headingRect(area.left() + 4, area.top() + fm.height() / 3, area.width() - 8, fm.height());
        painter->drawText(headingRect, Qt::AlignLeft | Qt::AlignVCenter,
                          fm.elidedText(chapter, Qt::ElideRight, headingRect.width()));
        area.setTop(area.top() + headerHeight(fm));
    }

    const QRect row = area.adjusted(2, 2, -2, -2);
    QPainterPath background;
    background.addRoundedRect(QRectF(row), theme::cornerRadius(8), theme::cornerRadius(8));
    painter->fillPath(background, selected ? pal.color(QPalette::Highlight) : pal.color(QPalette::Base));
    painter->setPen(QPen(focused ? pal.color(QPalette::Highlight) : pal.color(QPalette::Mid), focused ? 2 : 1));
    painter->drawPath(background);

    const QColor textColor = selected ? pal.color(QPalette::HighlightedText) : pal.color(QPalette::Text);
    const QColor mutedColor = selected ? pal.color(QPalette::HighlightedText)
                                       : (state == Locked ? tokens.pending : pal.color(QPalette::Text));

    // Status glyph.
    const int glyph = fm.height() + fm.height() / 2;
    const QPointF glyphCenter(row.left() + 10 + glyph / 2.0, row.center().y());
    const QRectF glyphRect(glyphCenter.x() - glyph / 2.0, glyphCenter.y() - glyph / 2.0, glyph, glyph);
    painter->setPen(QPen(selected ? textColor : (state == Locked ? tokens.pending : tokens.target), 2));
    if (state == Complete) {
        painter->setBrush(selected ? textColor : tokens.target);
        painter->drawEllipse(glyphRect);
        // The tick is green on an unselected row (the one colour the monochrome look keeps: "done" reads at a glance); the
        // disc behind it is unchanged. A selected row uses the highlight colours, where green would clash. The green is
        // dark on the light disc of a dark theme and light on the dark disc of a light theme, so it always shows.
        const QColor tick = tokens.dark ? QColor("#0A6B31") : QColor("#7CF0A8");
        painter->setPen(QPen(selected ? pal.color(QPalette::Highlight) : tick, 2.4, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        QPolygonF check;
        check << QPointF(glyphRect.left() + glyph * 0.27, glyphRect.top() + glyph * 0.52)
              << QPointF(glyphRect.left() + glyph * 0.44, glyphRect.top() + glyph * 0.68)
              << QPointF(glyphRect.left() + glyph * 0.74, glyphRect.top() + glyph * 0.34);
        painter->setBrush(Qt::NoBrush);
        painter->drawPolyline(check);
    } else if (state == Locked) {
        painter->setBrush(Qt::NoBrush);
        painter->drawEllipse(glyphRect);
        const qreal w = glyph * 0.36, h = glyph * 0.28;
        const QRectF body(glyphCenter.x() - w / 2, glyphCenter.y() - h / 4, w, h);
        painter->setBrush(selected ? textColor : tokens.pending);
        painter->setPen(Qt::NoPen);
        painter->drawRoundedRect(body, 2, 2);
        painter->setPen(QPen(selected ? textColor : tokens.pending, 1.6));
        painter->setBrush(Qt::NoBrush);
        painter->drawArc(QRectF(glyphCenter.x() - w * 0.32, body.top() - h * 0.75, w * 0.64, h * 1.1), 0, 180 * 16);
    } else {
        painter->setBrush(Qt::NoBrush);
        painter->drawEllipse(glyphRect);
        painter->setPen(textColor);
        QFont numberFont = option.font;
        numberFont.setBold(true);
        painter->setFont(numberFont);
        painter->drawText(glyphRect, Qt::AlignCenter, QString::number(index.data(OrderRole).toInt()));
    }

    // Stars on the right, only for completed lessons.
    int rightEdge = row.right() - 10;
    if (state == Complete) {
        const qreal radius = fm.height() * 0.42;
        const qreal step = radius * 2.3;
        for (int i = 2; i >= 0; --i) {
            const QPointF center(rightEdge - radius - (2 - i) * step, row.center().y());
            painter->setPen(QPen(selected ? textColor : tokens.target, 1.5));
            painter->setBrush(i < stars ? (selected ? textColor : tokens.target) : Qt::NoBrush);
            painter->drawPolygon(starPolygon(center, radius));
        }
        rightEdge -= static_cast<int>(3 * radius * 2.3 + 8);
    }

    // Title and detail.
    const int textLeft = static_cast<int>(glyphRect.right()) + 12;
    const int textWidth = qMax(0, rightEdge - textLeft);
    QFont titleFont = option.font;
    titleFont.setBold(true);
    painter->setFont(titleFont);
    painter->setPen(textColor);
    const QFontMetrics titleMetrics(titleFont);
    const QRect titleRect(textLeft, row.top() + 6, textWidth, fm.height());
    painter->drawText(titleRect, Qt::AlignLeft | Qt::AlignVCenter,
                      titleMetrics.elidedText(index.data(TitleRole).toString(), Qt::ElideRight, textWidth));
    painter->setFont(option.font);
    painter->setPen(mutedColor);
    const QRect detailRect(textLeft, titleRect.bottom() + 2, textWidth, fm.height());
    painter->drawText(detailRect, Qt::AlignLeft | Qt::AlignVCenter,
                      fm.elidedText(index.data(DetailRole).toString(), Qt::ElideRight, textWidth));
    painter->restore();
}

}  // namespace typing::ui
