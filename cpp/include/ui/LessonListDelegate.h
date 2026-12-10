#pragma once

#include <QStyledItemDelegate>

namespace typing::ui {

/// Paints a lesson row: optional chapter heading, a status glyph (locked, ready, complete), the lesson title,
/// its keys and progress, and earned stars. The item's display text stays the full sentence, so screen readers
/// and the keyboard behave exactly as with a plain list.
class LessonListDelegate final : public QStyledItemDelegate {
    Q_OBJECT

public:
    enum Role {
        ChapterRole = Qt::UserRole + 2,  ///< QString; set only on the first lesson of a chapter
        StateRole = Qt::UserRole + 3,    ///< int, a State value
        StarsRole = Qt::UserRole + 4,    ///< int, 0 to 3
        OrderRole = Qt::UserRole + 5,    ///< int, the lesson number
        TitleRole = Qt::UserRole + 6,    ///< QString
        DetailRole = Qt::UserRole + 7,   ///< QString, keys and progress
    };
    enum State { Locked = 0, Ready = 1, Complete = 2 };

    using QStyledItemDelegate::QStyledItemDelegate;

    void paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const override;
    [[nodiscard]] QSize sizeHint(const QStyleOptionViewItem &option, const QModelIndex &index) const override;
};

}  // namespace typing::ui
