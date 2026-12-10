set(TYPING_INCLUDE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/include")

add_library(typing_domain STATIC
    src/domain/Attempt.cpp
    src/domain/ScoreCalculator.cpp
    include/domain/Attempt.h
    include/domain/CharacterStatus.h
    include/domain/KeyErrorSummary.h
    include/domain/Lesson.h
    include/domain/LessonProgress.h
    include/domain/PracticePrompt.h
    include/domain/ScoreCalculator.h
    include/domain/TestResult.h
    include/domain/UserProfile.h
)
target_include_directories(typing_domain PUBLIC "${TYPING_INCLUDE_DIR}")
target_compile_features(typing_domain PUBLIC cxx_std_20)

add_library(typing_application STATIC
    src/application/AdaptivePracticeGenerator.cpp
    src/application/KeyErrorAnalyzer.cpp
    src/application/LessonRunner.cpp
    src/application/PracticeContentPool.cpp
    src/application/ProgressService.cpp
    include/application/AdaptivePracticeGenerator.h
    include/application/ContentRepository.h
    include/application/KeyErrorAnalyzer.h
    include/application/LessonRepository.h
    include/application/LessonRunner.h
    include/application/ProgressRepository.h
    include/application/ProgressService.h
)
target_include_directories(typing_application PUBLIC "${TYPING_INCLUDE_DIR}")
target_link_libraries(typing_application PUBLIC typing_domain)
target_compile_features(typing_application PUBLIC cxx_std_20)

add_library(typing_infrastructure STATIC
    src/infrastructure/JsonLessonContentRepository.cpp
    src/infrastructure/JsonPracticeContentRepository.cpp
    src/infrastructure/JsonProgressRepository.cpp
    include/infrastructure/JsonLessonContentRepository.h
    include/infrastructure/JsonPracticeContentRepository.h
    include/infrastructure/JsonProgressRepository.h
)
target_include_directories(typing_infrastructure PUBLIC "${TYPING_INCLUDE_DIR}")
target_link_libraries(typing_infrastructure
    PUBLIC typing_application typing_domain
    PRIVATE Qt6::Core
)
target_compile_features(typing_infrastructure PUBLIC cxx_std_20)

qt_add_executable(typing_speed_tester
    src/app/main.cpp
    src/ui/LiveTypingWidget.cpp
    src/ui/MainWindow.cpp
    src/ui/PracticeView.cpp
    src/ui/SettingsView.cpp
    src/ui/TeachingView.cpp
    include/ui/LiveTypingWidget.h
    include/ui/MainWindow.h
    include/ui/PracticeView.h
    include/ui/SettingsView.h
    include/ui/TeachingView.h
)

target_include_directories(typing_speed_tester PRIVATE "${TYPING_INCLUDE_DIR}")

target_compile_definitions(typing_speed_tester
    PRIVATE
        TYPING_RESOURCES_DIR="${CMAKE_SOURCE_DIR}/resources"
)

target_link_libraries(typing_speed_tester PRIVATE typing_domain typing_application typing_infrastructure Qt6::Widgets)

set_target_properties(typing_speed_tester PROPERTIES
    OUTPUT_NAME "TypingSpeedTester"
    WIN32_EXECUTABLE TRUE
    MACOSX_BUNDLE TRUE
    MACOSX_BUNDLE_BUNDLE_NAME "Typing Speed Tester"
    MACOSX_BUNDLE_GUI_IDENTIFIER "org.typingspeedtester.app"
)
