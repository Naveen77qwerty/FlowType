add_library(typing_domain STATIC
    Attempt.cpp
    Attempt.h
    CharacterStatus.h
    Lesson.h
    LessonProgress.h
    KeyErrorSummary.h
    PracticePrompt.h
    ScoreCalculator.cpp
    ScoreCalculator.h
    TestResult.h
    UserProfile.h
)

target_include_directories(typing_domain
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/..
)

target_compile_features(typing_domain PUBLIC cxx_std_20)
