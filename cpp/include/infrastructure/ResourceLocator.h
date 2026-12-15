#pragma once

#include <QDir>
#include <QFileInfo>
#include <QString>
#include <QStringList>

namespace typing::infrastructure {

/// Every place a data file (lessons, practice passages) can live, best first. One list serves every platform:
///  - beside the program, in `resources/`: a Windows folder, or the build tree (the build copies the files there);
///  - `../Resources/resources/`: a macOS bundle, where the program is in Contents/MacOS;
///  - `../share/flowtype/resources/`: an install tree, where the program is in bin/ (Linux, and Windows installs).
[[nodiscard]] inline QStringList resourceCandidates(const QString& applicationDir, const QString& relativePath) {
    const QDir dir(applicationDir);
    const QStringList roots = {QStringLiteral("resources"), QStringLiteral("../Resources/resources"),
                               QStringLiteral("../share/flowtype/resources")};
    QStringList candidates;
    for (const QString& root : roots) {
        candidates.push_back(QDir::cleanPath(dir.filePath(root + QLatin1Char('/') + relativePath)));
    }
    return candidates;
}

/// The first candidate that exists. When none does, the first candidate, so the error that follows names a real path.
[[nodiscard]] inline QString findResource(const QString& applicationDir, const QString& relativePath) {
    const QStringList candidates = resourceCandidates(applicationDir, relativePath);
    for (const QString& candidate : candidates) {
        if (QFileInfo::exists(candidate)) {
            return candidate;
        }
    }
    return candidates.front();
}

}  // namespace typing::infrastructure
