#include "infrastructure/ResourceLocator.h"

#include <QDir>
#include <QFile>
#include <QTemporaryDir>

#include <cassert>

using typing::infrastructure::findResource;
using typing::infrastructure::resourceCandidates;

namespace {

void touch(const QString &path) {
    assert(QDir().mkpath(QFileInfo(path).absolutePath()));
    QFile file(path);
    assert(file.open(QIODevice::WriteOnly));
}

/// Windows folder and build tree: the data sits in resources/ next to the program.
void testFindsResourcesBesideTheProgram() {
    QTemporaryDir root;
    touch(root.filePath("app/resources/lessons/foundation.json"));
    assert(findResource(root.filePath("app"), "lessons/foundation.json") ==
           QDir::cleanPath(root.filePath("app/resources/lessons/foundation.json")));
}

/// macOS bundle: the program is in Contents/MacOS and the data in Contents/Resources/resources.
void testFindsResourcesInAMacBundle() {
    QTemporaryDir root;
    touch(root.filePath("FlowType.app/Contents/Resources/resources/lessons/foundation.json"));
    assert(findResource(root.filePath("FlowType.app/Contents/MacOS"), "lessons/foundation.json") ==
           QDir::cleanPath(root.filePath("FlowType.app/Contents/Resources/resources/lessons/foundation.json")));
}

/// Install tree (Linux, Windows install): the program is in bin/ and the data in share/flowtype/resources.
void testFindsResourcesInAnInstallTree() {
    QTemporaryDir root;
    touch(root.filePath("prefix/share/flowtype/resources/practice/prompts.json"));
    assert(findResource(root.filePath("prefix/bin"), "practice/prompts.json") ==
           QDir::cleanPath(root.filePath("prefix/share/flowtype/resources/practice/prompts.json")));
}

/// Beside the program wins, so a build tree or portable folder is never shadowed by an older installed copy.
void testPrefersTheCopyBesideTheProgram() {
    QTemporaryDir root;
    touch(root.filePath("prefix/bin/resources/practice/prompts.json"));
    touch(root.filePath("prefix/share/flowtype/resources/practice/prompts.json"));
    assert(findResource(root.filePath("prefix/bin"), "practice/prompts.json") ==
           QDir::cleanPath(root.filePath("prefix/bin/resources/practice/prompts.json")));
}

/// Nothing found: still a real path, so the error the learner sees says where the app looked first.
void testMissingResourceNamesTheFirstPlaceLooked() {
    QTemporaryDir root;
    const QString found = findResource(root.filePath("app"), "lessons/foundation.json");
    assert(found == resourceCandidates(root.filePath("app"), "lessons/foundation.json").front());
    assert(!QFileInfo::exists(found));
}

}  // namespace

int main() {
    testFindsResourcesBesideTheProgram();
    testFindsResourcesInAMacBundle();
    testFindsResourcesInAnInstallTree();
    testPrefersTheCopyBesideTheProgram();
    testMissingResourceNamesTheFirstPlaceLooked();
    return 0;
}
