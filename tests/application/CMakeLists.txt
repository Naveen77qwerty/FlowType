add_executable(practice_content_pool_tests
    PracticeContentPoolTest.cpp
)

target_link_libraries(practice_content_pool_tests
    PRIVATE
        typing_application
)

add_test(NAME practice_content_pool_tests COMMAND practice_content_pool_tests)

add_executable(json_practice_repository_tests
    JsonPracticeContentRepositoryTest.cpp
)

target_link_libraries(json_practice_repository_tests
    PRIVATE
        typing_infrastructure
)

target_compile_definitions(json_practice_repository_tests
    PRIVATE
        TYPING_RESOURCES_DIR="${CMAKE_SOURCE_DIR}/resources"
)

add_test(NAME json_practice_repository_tests COMMAND json_practice_repository_tests)

add_executable(json_progress_repository_tests
    JsonProgressRepositoryTest.cpp
)

target_link_libraries(json_progress_repository_tests
    PRIVATE
        typing_infrastructure
        Qt6::Core
)

add_test(NAME json_progress_repository_tests COMMAND json_progress_repository_tests)

add_executable(user_profiles_tests
    UserProfilesTest.cpp
)

target_link_libraries(user_profiles_tests
    PRIVATE
        typing_infrastructure
        Qt6::Core
)

add_test(NAME user_profiles_tests COMMAND user_profiles_tests)

add_executable(json_lesson_repository_tests
    JsonLessonRepositoryTest.cpp
)

target_link_libraries(json_lesson_repository_tests
    PRIVATE
        typing_infrastructure
)

target_compile_definitions(json_lesson_repository_tests
    PRIVATE
        TYPING_RESOURCES_DIR="${CMAKE_SOURCE_DIR}/resources"
)

add_test(NAME json_lesson_repository_tests COMMAND json_lesson_repository_tests)

add_executable(lesson_runner_tests
    LessonRunnerTest.cpp
)

target_link_libraries(lesson_runner_tests
    PRIVATE
        typing_application
)

add_test(NAME lesson_runner_tests COMMAND lesson_runner_tests)

add_executable(key_error_analyzer_tests
    KeyErrorAnalyzerTest.cpp
)

target_link_libraries(key_error_analyzer_tests
    PRIVATE
        typing_application
)

add_test(NAME key_error_analyzer_tests COMMAND key_error_analyzer_tests)

add_executable(adaptive_practice_generator_tests
    AdaptivePracticeGeneratorTest.cpp
)

target_link_libraries(adaptive_practice_generator_tests
    PRIVATE
        typing_application
)

add_test(NAME adaptive_practice_generator_tests COMMAND adaptive_practice_generator_tests)

add_executable(keyboard_layout_tests
    KeyboardLayoutTest.cpp
)

target_link_libraries(keyboard_layout_tests
    PRIVATE
        typing_application
)

add_test(NAME keyboard_layout_tests COMMAND keyboard_layout_tests)

add_executable(keyboard_layout_catalog_tests
    KeyboardLayoutCatalogTest.cpp
)

target_link_libraries(keyboard_layout_catalog_tests
    PRIVATE
        typing_application
)

add_test(NAME keyboard_layout_catalog_tests COMMAND keyboard_layout_catalog_tests)

add_executable(keyboard_board_tests
    KeyboardBoardTest.cpp
)

target_link_libraries(keyboard_board_tests
    PRIVATE
        typing_application
)

add_test(NAME keyboard_board_tests COMMAND keyboard_board_tests)

add_executable(lesson_content_tests
    LessonContentTest.cpp
)

target_link_libraries(lesson_content_tests
    PRIVATE
        typing_application
        typing_infrastructure
)

target_compile_definitions(lesson_content_tests
    PRIVATE
        TYPING_RESOURCES_DIR="${CMAKE_SOURCE_DIR}/resources"
)

add_test(NAME lesson_content_tests COMMAND lesson_content_tests)

add_executable(lesson_localizer_tests
    LessonLocalizerTest.cpp
)

target_link_libraries(lesson_localizer_tests
    PRIVATE
        typing_application
        typing_infrastructure
)

target_compile_definitions(lesson_localizer_tests
    PRIVATE
        TYPING_RESOURCES_DIR="${CMAKE_SOURCE_DIR}/resources"
)

add_test(NAME lesson_localizer_tests COMMAND lesson_localizer_tests)

add_executable(star_rating_tests
    StarRatingTest.cpp
)

target_link_libraries(star_rating_tests
    PRIVATE
        typing_application
)

add_test(NAME star_rating_tests COMMAND star_rating_tests)

add_executable(resource_locator_tests
    ResourceLocatorTest.cpp
)

target_link_libraries(resource_locator_tests
    PRIVATE
        typing_infrastructure
        Qt6::Core
)

add_test(NAME resource_locator_tests COMMAND resource_locator_tests)

add_executable(personalization_tests
    PersonalizationTest.cpp
)

target_link_libraries(personalization_tests
    PRIVATE
        typing_application
)

add_test(NAME personalization_tests COMMAND personalization_tests)

add_executable(personalization_simulation_tests
    PersonalizationSimulationTest.cpp
)

target_link_libraries(personalization_simulation_tests
    PRIVATE
        typing_application
)

add_test(NAME personalization_simulation_tests COMMAND personalization_simulation_tests)

add_executable(sentence_generator_tests
    SentenceGeneratorTest.cpp
)

target_link_libraries(sentence_generator_tests
    PRIVATE
        typing_application
)

add_test(NAME sentence_generator_tests COMMAND sentence_generator_tests)

add_executable(practice_coach_tests
    PracticeCoachTest.cpp
)

target_link_libraries(practice_coach_tests
    PRIVATE
        typing_application
)

add_test(NAME practice_coach_tests COMMAND practice_coach_tests)
