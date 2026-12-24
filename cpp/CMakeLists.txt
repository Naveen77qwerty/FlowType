set(TYPING_INCLUDE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/include")

add_library(typing_domain STATIC
    src/domain/Attempt.cpp
    src/domain/ScoreCalculator.cpp
    src/domain/SkillModel.cpp
    include/domain/Attempt.h
    include/domain/CharacterStatus.h
    include/domain/KeyErrorSummary.h
    include/domain/Lesson.h
    include/domain/LessonProgress.h
    include/domain/PracticePrompt.h
    include/domain/ScoreCalculator.h
    include/domain/SkillModel.h
    include/domain/TestResult.h
    include/domain/TypingObservation.h
    include/domain/UserProfile.h
)
target_include_directories(typing_domain PUBLIC "${TYPING_INCLUDE_DIR}")
target_compile_features(typing_domain PUBLIC cxx_std_20)

add_library(typing_application STATIC
    src/application/AdaptivePracticeGenerator.cpp
    src/application/CommonWords.cpp
    src/application/ExerciseGenerator.cpp
    src/application/KeyboardBoard.cpp
    src/application/KeyboardLayout.cpp
    src/application/KeyboardLayoutCatalog.cpp
    src/application/KeyErrorAnalyzer.cpp
    src/application/KeySet.cpp
    src/application/LessonLocalizer.cpp
    src/application/LessonRunner.cpp
    src/application/PracticeCoach.cpp
    src/application/PracticeContentPool.cpp
    src/application/ProgressService.cpp
    src/application/SentenceBank.cpp
    src/application/SentenceGenerator.cpp
    src/application/SkillAssessor.cpp
    src/application/StarRating.cpp
    src/application/UserStats.cpp
    include/application/AdaptivePracticeGenerator.h
    include/application/ContentRepository.h
    include/application/ExerciseGenerator.h
    include/application/KeyErrorAnalyzer.h
    include/application/KeySet.h
    include/application/KeyboardBoard.h
    include/application/KeyboardLayout.h
    include/application/LessonLocalizer.h
    include/application/LessonRepository.h
    include/application/LessonRunner.h
    include/application/ProgressRepository.h
    include/application/PracticeCoach.h
    include/application/ProgressService.h
    include/application/SentenceGenerator.h
    include/application/SkillAssessor.h
    include/application/StarRating.h
    include/application/Utf8.h
    include/application/UserDirectory.h
    include/application/UserStats.h
)
target_include_directories(typing_application PUBLIC "${TYPING_INCLUDE_DIR}")
target_link_libraries(typing_application PUBLIC typing_domain)
target_compile_features(typing_application PUBLIC cxx_std_20)

add_library(typing_infrastructure STATIC
    src/infrastructure/JsonLessonContentRepository.cpp
    src/infrastructure/JsonPracticeContentRepository.cpp
    src/infrastructure/JsonProgressRepository.cpp
    src/infrastructure/JsonUserDirectory.cpp
    include/infrastructure/JsonLessonContentRepository.h
    include/infrastructure/JsonPracticeContentRepository.h
    include/infrastructure/JsonProgressRepository.h
    include/infrastructure/JsonUserDirectory.h
)
target_include_directories(typing_infrastructure PUBLIC "${TYPING_INCLUDE_DIR}")
target_link_libraries(typing_infrastructure
    PUBLIC typing_application typing_domain
    PRIVATE Qt6::Core
)
target_compile_features(typing_infrastructure PUBLIC cxx_std_20)

# Every window and widget lives in one static library so the program and each UI test compile them once, not once per
# test. MainWindow stays out of it: it is the one file that tests compile with a source-folder fallback for the lesson
# content (see TYPING_RESOURCES_DIR), which must never be baked into the shipped program.
add_library(typing_ui STATIC
    src/ui/LiveTypingWidget.cpp
    src/ui/KeyboardPanel.cpp
    src/ui/KeyboardWidget.cpp
    src/ui/LessonCards.cpp
    src/ui/LessonListDelegate.cpp
    src/ui/PracticeView.cpp
    src/ui/SettingsView.cpp
    src/ui/SplashView.cpp
    src/ui/TeachingView.cpp
    src/ui/TypingViews.cpp
    include/ui/LiveTypingWidget.h
    include/ui/KeyboardPanel.h
    include/ui/KeyboardWidget.h
    include/ui/LessonCards.h
    include/ui/FingerColors.h
    include/ui/LessonListDelegate.h
    include/ui/PracticeView.h
    include/ui/SettingsView.h
    include/ui/SplashView.h
    include/ui/Theme.h
    include/ui/TeachingView.h
    include/ui/TypingViews.h
)
target_include_directories(typing_ui PUBLIC "${TYPING_INCLUDE_DIR}")
# The home page shows the major version ("v2"); the program and the tests that open the window both see it.
target_compile_definitions(typing_ui PUBLIC FLOWTYPE_VERSION_MAJOR=${PROJECT_VERSION_MAJOR})
target_link_libraries(typing_ui
    PUBLIC typing_application typing_infrastructure typing_domain Qt6::Widgets Qt6::Svg
)

qt_add_executable(flowtype
    src/app/main.cpp
    src/ui/MainWindow.cpp
    include/ui/MainWindow.h
)

# The program icon (source images in packaging/icons): Windows embeds it through a resource file, macOS takes the .icns
# into the bundle, and on Linux the desktop entry below points at the installed PNG.
if(WIN32)
    target_sources(flowtype PRIVATE "${CMAKE_SOURCE_DIR}/packaging/windows/flowtype.rc")
elseif(APPLE)
    set(FLOWTYPE_MAC_ICON "${CMAKE_SOURCE_DIR}/packaging/icons/flowtype.icns")
    target_sources(flowtype PRIVATE "${FLOWTYPE_MAC_ICON}")
    set_source_files_properties("${FLOWTYPE_MAC_ICON}" PROPERTIES MACOSX_PACKAGE_LOCATION Resources)
endif()

target_include_directories(flowtype PRIVATE "${TYPING_INCLUDE_DIR}")

# The program finds its lessons and passages relative to itself (see ResourceLocator.h), never at a path baked in from
# this checkout. The build copies them next to the program on every build, so editing a content file and rebuilding is
# enough, and the build tree runs exactly as an installed copy does.
if(APPLE)
    set(FLOWTYPE_BUILD_RESOURCES "$<TARGET_BUNDLE_CONTENT_DIR:flowtype>/Resources/resources")
else()
    set(FLOWTYPE_BUILD_RESOURCES "$<TARGET_FILE_DIR:flowtype>/resources")
endif()
add_custom_target(flowtype_resources ALL
    COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_SOURCE_DIR}/resources" "${FLOWTYPE_BUILD_RESOURCES}"
    COMMENT "Copying lessons and practice passages next to FlowType"
)
add_dependencies(flowtype flowtype_resources)

target_link_libraries(flowtype PRIVATE typing_ui)

set_target_properties(flowtype PROPERTIES
    OUTPUT_NAME "FlowType"
    WIN32_EXECUTABLE TRUE
    MACOSX_BUNDLE TRUE
    MACOSX_BUNDLE_BUNDLE_NAME "FlowType"
    MACOSX_BUNDLE_GUI_IDENTIFIER "org.flowtype.app"
    MACOSX_BUNDLE_ICON_FILE "flowtype.icns"
    MACOSX_BUNDLE_SHORT_VERSION_STRING "${PROJECT_VERSION}"
    MACOSX_BUNDLE_BUNDLE_VERSION "${PROJECT_VERSION}"
)

# Install layout: macOS gets FlowType.app with the content inside it; Windows and Linux get bin/ for the program and
# share/flowtype/resources for the content. On Windows and macOS Qt's own deploy step then copies in the Qt libraries
# and plugins the program needs. Linux uses the system's Qt, so its package lists Qt 6 as a requirement.
include(GNUInstallDirs)
if(APPLE)
    install(TARGETS flowtype BUNDLE DESTINATION .)
    install(DIRECTORY "${CMAKE_SOURCE_DIR}/resources/" DESTINATION FlowType.app/Contents/Resources/resources)
else()
    install(TARGETS flowtype RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
    install(DIRECTORY "${CMAKE_SOURCE_DIR}/resources/" DESTINATION ${CMAKE_INSTALL_DATADIR}/flowtype/resources)
    if(UNIX)
        install(FILES "${CMAKE_SOURCE_DIR}/packaging/flowtype.desktop" DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
        install(FILES "${CMAKE_SOURCE_DIR}/packaging/icons/flowtype.png"
                DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/512x512/apps)
    endif()
endif()
if(WIN32 OR APPLE)
    qt_generate_deploy_app_script(TARGET flowtype OUTPUT_SCRIPT flowtype_deploy_script NO_UNSUPPORTED_PLATFORM_ERROR)
    install(SCRIPT ${flowtype_deploy_script})
endif()
