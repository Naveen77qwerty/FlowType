find_package(Qt6 REQUIRED COMPONENTS Core)

add_library(typing_infrastructure STATIC
    JsonPracticeContentRepository.cpp
    JsonPracticeContentRepository.h
    JsonProgressRepository.cpp
    JsonProgressRepository.h
    JsonLessonContentRepository.cpp
    JsonLessonContentRepository.h
)

target_include_directories(typing_infrastructure
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/..
)

target_link_libraries(typing_infrastructure
    PUBLIC
        typing_application
        typing_domain
    PRIVATE
        Qt6::Core
)

target_compile_features(typing_infrastructure PUBLIC cxx_std_20)
