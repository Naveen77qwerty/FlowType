#pragma once

#include <QFontDatabase>
#include <QHash>
#include <QString>
#include <QStringList>

namespace typing::ui::fonts {

/// Makes the font file usable by the application and returns the families it provides. An empty list means the file
/// is missing or is not a font. A file is registered once, however often it is asked for.
inline QStringList registerFile(const QString &path) {
    static QHash<QString, QStringList> registered;
    const auto known = registered.constFind(path);
    if (known != registered.constEnd()) {
        return known.value();
    }
    const int id = QFontDatabase::addApplicationFont(path);
    const QStringList families = id < 0 ? QStringList() : QFontDatabase::applicationFontFamilies(id);
    if (id >= 0) {
        registered.insert(path, families);
    }
    return families;
}

/// Every family the learner can pick, sorted.
inline QStringList availableFamilies() {
    QStringList families = QFontDatabase::families();
    families.sort(Qt::CaseInsensitive);
    return families;
}

}  // namespace typing::ui::fonts
