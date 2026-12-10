add_library(typing_application STATIC
    AdaptivePracticeGenerator.cpp
    AdaptivePracticeGenerator.h
    ContentRepository.h
    KeyErrorAnalyzer.cpp
    KeyErrorAnalyzer.h
    LessonRepository.h
    LessonRunner.cpp
    LessonRunner.h
    PracticeContentPool.cpp
    PracticeContentPool.h
    ProgressRepository.h
    ProgressService.cpp
    ProgressService.h
)

target_include_directories(typing_application
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/..
)

target_link_libraries(typing_application
    PUBLIC
        typing_domain
)

target_compile_features(typing_application PUBLIC cxx_std_20)
