find_package(Qt6 REQUIRED COMPONENTS Widgets Test)

add_executable(live_typing_widget_tests
    LiveTypingWidgetTest.cpp
    ${CMAKE_SOURCE_DIR}/cpp/src/ui/LiveTypingWidget.cpp
    ${CMAKE_SOURCE_DIR}/cpp/src/ui/TypingViews.cpp
    ${CMAKE_SOURCE_DIR}/cpp/include/ui/TypingViews.h
    ${CMAKE_SOURCE_DIR}/cpp/include/ui/LiveTypingWidget.h
    ${CMAKE_SOURCE_DIR}/cpp/src/ui/KeyboardWidget.cpp
    ${CMAKE_SOURCE_DIR}/cpp/include/ui/KeyboardWidget.h
)

target_include_directories(live_typing_widget_tests
    PRIVATE
        ${CMAKE_SOURCE_DIR}/cpp/include
)

target_link_libraries(live_typing_widget_tests
    PRIVATE
        typing_application
        typing_domain
        Qt6::Widgets
        Qt6::Test
)

add_test(NAME live_typing_widget_tests COMMAND live_typing_widget_tests)
set_tests_properties(live_typing_widget_tests PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
)

add_executable(practice_view_tests
    PracticeViewTest.cpp
    ${CMAKE_SOURCE_DIR}/cpp/src/ui/LiveTypingWidget.cpp
    ${CMAKE_SOURCE_DIR}/cpp/src/ui/TypingViews.cpp
    ${CMAKE_SOURCE_DIR}/cpp/include/ui/TypingViews.h
    ${CMAKE_SOURCE_DIR}/cpp/include/ui/LiveTypingWidget.h
    ${CMAKE_SOURCE_DIR}/cpp/src/ui/PracticeView.cpp
    ${CMAKE_SOURCE_DIR}/cpp/include/ui/PracticeView.h
    ${CMAKE_SOURCE_DIR}/cpp/src/ui/KeyboardWidget.cpp
    ${CMAKE_SOURCE_DIR}/cpp/include/ui/KeyboardWidget.h
)

target_include_directories(practice_view_tests
    PRIVATE
        ${CMAKE_SOURCE_DIR}/cpp/include
)

target_link_libraries(practice_view_tests
    PRIVATE
        typing_application
        typing_domain
        Qt6::Widgets
        Qt6::Test
)

add_test(NAME practice_view_tests COMMAND practice_view_tests)
set_tests_properties(practice_view_tests PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
)

add_executable(teaching_view_tests
    TeachingViewTest.cpp
    ${CMAKE_SOURCE_DIR}/cpp/src/ui/LiveTypingWidget.cpp
    ${CMAKE_SOURCE_DIR}/cpp/src/ui/TypingViews.cpp
    ${CMAKE_SOURCE_DIR}/cpp/include/ui/TypingViews.h
    ${CMAKE_SOURCE_DIR}/cpp/include/ui/LiveTypingWidget.h
    ${CMAKE_SOURCE_DIR}/cpp/src/ui/TeachingView.cpp
    ${CMAKE_SOURCE_DIR}/cpp/src/ui/LessonCards.cpp
    ${CMAKE_SOURCE_DIR}/cpp/include/ui/LessonCards.h
    ${CMAKE_SOURCE_DIR}/cpp/src/ui/LessonListDelegate.cpp
    ${CMAKE_SOURCE_DIR}/cpp/include/ui/LessonListDelegate.h
    ${CMAKE_SOURCE_DIR}/cpp/include/ui/TeachingView.h
    ${CMAKE_SOURCE_DIR}/cpp/src/ui/KeyboardWidget.cpp
    ${CMAKE_SOURCE_DIR}/cpp/include/ui/KeyboardWidget.h
)

target_include_directories(teaching_view_tests
    PRIVATE
        ${CMAKE_SOURCE_DIR}/cpp/include
)

target_link_libraries(teaching_view_tests
    PRIVATE
        typing_application
        typing_infrastructure
        typing_domain
        Qt6::Widgets
        Qt6::Test
)

target_compile_definitions(teaching_view_tests
    PRIVATE
        TYPING_RESOURCES_DIR="${CMAKE_SOURCE_DIR}/resources"
)

add_test(NAME teaching_view_tests COMMAND teaching_view_tests)
set_tests_properties(teaching_view_tests PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
)

add_executable(settings_view_tests
    SettingsViewTest.cpp
    ${CMAKE_SOURCE_DIR}/cpp/src/ui/SettingsView.cpp
    ${CMAKE_SOURCE_DIR}/cpp/include/ui/SettingsView.h
)

target_include_directories(settings_view_tests
    PRIVATE
        ${CMAKE_SOURCE_DIR}/cpp/include
)

target_link_libraries(settings_view_tests
    PRIVATE
        typing_application
        typing_infrastructure
        typing_domain
        Qt6::Widgets
        Qt6::Test
)

add_test(NAME settings_view_tests COMMAND settings_view_tests)
set_tests_properties(settings_view_tests PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
)

add_executable(main_window_accessibility_tests
    MainWindowAccessibilityTest.cpp
    ${CMAKE_SOURCE_DIR}/cpp/src/ui/MainWindow.cpp
    ${CMAKE_SOURCE_DIR}/cpp/include/ui/MainWindow.h
    ${CMAKE_SOURCE_DIR}/cpp/src/ui/PracticeView.cpp
    ${CMAKE_SOURCE_DIR}/cpp/include/ui/PracticeView.h
    ${CMAKE_SOURCE_DIR}/cpp/src/ui/TeachingView.cpp
    ${CMAKE_SOURCE_DIR}/cpp/src/ui/LessonCards.cpp
    ${CMAKE_SOURCE_DIR}/cpp/include/ui/LessonCards.h
    ${CMAKE_SOURCE_DIR}/cpp/src/ui/LessonListDelegate.cpp
    ${CMAKE_SOURCE_DIR}/cpp/include/ui/LessonListDelegate.h
    ${CMAKE_SOURCE_DIR}/cpp/include/ui/TeachingView.h
    ${CMAKE_SOURCE_DIR}/cpp/src/ui/LiveTypingWidget.cpp
    ${CMAKE_SOURCE_DIR}/cpp/src/ui/TypingViews.cpp
    ${CMAKE_SOURCE_DIR}/cpp/include/ui/TypingViews.h
    ${CMAKE_SOURCE_DIR}/cpp/include/ui/LiveTypingWidget.h
    ${CMAKE_SOURCE_DIR}/cpp/src/ui/SettingsView.cpp
    ${CMAKE_SOURCE_DIR}/cpp/include/ui/SettingsView.h
    ${CMAKE_SOURCE_DIR}/cpp/src/ui/SplashView.cpp
    ${CMAKE_SOURCE_DIR}/cpp/include/ui/SplashView.h
    ${CMAKE_SOURCE_DIR}/cpp/src/ui/KeyboardWidget.cpp
    ${CMAKE_SOURCE_DIR}/cpp/include/ui/KeyboardWidget.h
)

target_include_directories(main_window_accessibility_tests
    PRIVATE
        ${CMAKE_SOURCE_DIR}/cpp/include
)

target_compile_definitions(main_window_accessibility_tests
    PRIVATE
        TYPING_RESOURCES_DIR="${CMAKE_SOURCE_DIR}/resources"
)

target_link_libraries(main_window_accessibility_tests
    PRIVATE
        typing_application
        typing_infrastructure
        typing_domain
        Qt6::Widgets
        Qt6::Svg
        Qt6::Test
)

add_test(NAME main_window_accessibility_tests COMMAND main_window_accessibility_tests)
set_tests_properties(main_window_accessibility_tests PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
)

foreach(name typing_views_tests:TypingViewsTest theme_tests:ThemeTest keyboard_widget_tests:KeyboardWidgetTest lesson_cards_tests:LessonCardsTest)
    string(REPLACE ":" ";" parts "${name}")
    list(GET parts 0 target)
    list(GET parts 1 source)
    add_executable(${target}
        ${source}.cpp
        ${CMAKE_SOURCE_DIR}/cpp/src/ui/LiveTypingWidget.cpp
        ${CMAKE_SOURCE_DIR}/cpp/include/ui/LiveTypingWidget.h
        ${CMAKE_SOURCE_DIR}/cpp/src/ui/TypingViews.cpp
        ${CMAKE_SOURCE_DIR}/cpp/include/ui/TypingViews.h
        ${CMAKE_SOURCE_DIR}/cpp/src/ui/KeyboardWidget.cpp
        ${CMAKE_SOURCE_DIR}/cpp/include/ui/KeyboardWidget.h
        ${CMAKE_SOURCE_DIR}/cpp/src/ui/LessonCards.cpp
        ${CMAKE_SOURCE_DIR}/cpp/include/ui/LessonCards.h
    )
    target_include_directories(${target} PRIVATE ${CMAKE_SOURCE_DIR}/cpp/include)
    target_link_libraries(${target} PRIVATE typing_application typing_domain Qt6::Widgets Qt6::Test)
    add_test(NAME ${target} COMMAND ${target})
    set_tests_properties(${target} PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endforeach()

add_executable(home_navigation_tests
    HomeNavigationTest.cpp
    ${CMAKE_SOURCE_DIR}/cpp/src/ui/MainWindow.cpp
    ${CMAKE_SOURCE_DIR}/cpp/include/ui/MainWindow.h
    ${CMAKE_SOURCE_DIR}/cpp/src/ui/PracticeView.cpp
    ${CMAKE_SOURCE_DIR}/cpp/include/ui/PracticeView.h
    ${CMAKE_SOURCE_DIR}/cpp/src/ui/TeachingView.cpp
    ${CMAKE_SOURCE_DIR}/cpp/src/ui/LessonCards.cpp
    ${CMAKE_SOURCE_DIR}/cpp/include/ui/LessonCards.h
    ${CMAKE_SOURCE_DIR}/cpp/src/ui/LessonListDelegate.cpp
    ${CMAKE_SOURCE_DIR}/cpp/include/ui/LessonListDelegate.h
    ${CMAKE_SOURCE_DIR}/cpp/include/ui/TeachingView.h
    ${CMAKE_SOURCE_DIR}/cpp/src/ui/LiveTypingWidget.cpp
    ${CMAKE_SOURCE_DIR}/cpp/src/ui/TypingViews.cpp
    ${CMAKE_SOURCE_DIR}/cpp/include/ui/TypingViews.h
    ${CMAKE_SOURCE_DIR}/cpp/include/ui/LiveTypingWidget.h
    ${CMAKE_SOURCE_DIR}/cpp/src/ui/SettingsView.cpp
    ${CMAKE_SOURCE_DIR}/cpp/include/ui/SettingsView.h
    ${CMAKE_SOURCE_DIR}/cpp/src/ui/SplashView.cpp
    ${CMAKE_SOURCE_DIR}/cpp/include/ui/SplashView.h
    ${CMAKE_SOURCE_DIR}/cpp/src/ui/KeyboardWidget.cpp
    ${CMAKE_SOURCE_DIR}/cpp/include/ui/KeyboardWidget.h
)

target_include_directories(home_navigation_tests
    PRIVATE
        ${CMAKE_SOURCE_DIR}/cpp/include
)

target_compile_definitions(home_navigation_tests
    PRIVATE
        TYPING_RESOURCES_DIR="${CMAKE_SOURCE_DIR}/resources"
)

target_link_libraries(home_navigation_tests
    PRIVATE
        typing_application
        typing_infrastructure
        typing_domain
        Qt6::Widgets
        Qt6::Svg
        Qt6::Test
)

add_test(NAME home_navigation_tests COMMAND home_navigation_tests)
set_tests_properties(home_navigation_tests PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
)

add_executable(course_walk_tests
    CourseWalkTest.cpp
    ${CMAKE_SOURCE_DIR}/cpp/src/ui/MainWindow.cpp
    ${CMAKE_SOURCE_DIR}/cpp/include/ui/MainWindow.h
    ${CMAKE_SOURCE_DIR}/cpp/src/ui/PracticeView.cpp
    ${CMAKE_SOURCE_DIR}/cpp/include/ui/PracticeView.h
    ${CMAKE_SOURCE_DIR}/cpp/src/ui/TeachingView.cpp
    ${CMAKE_SOURCE_DIR}/cpp/src/ui/LessonCards.cpp
    ${CMAKE_SOURCE_DIR}/cpp/include/ui/LessonCards.h
    ${CMAKE_SOURCE_DIR}/cpp/src/ui/LessonListDelegate.cpp
    ${CMAKE_SOURCE_DIR}/cpp/include/ui/LessonListDelegate.h
    ${CMAKE_SOURCE_DIR}/cpp/include/ui/TeachingView.h
    ${CMAKE_SOURCE_DIR}/cpp/src/ui/LiveTypingWidget.cpp
    ${CMAKE_SOURCE_DIR}/cpp/src/ui/TypingViews.cpp
    ${CMAKE_SOURCE_DIR}/cpp/include/ui/TypingViews.h
    ${CMAKE_SOURCE_DIR}/cpp/include/ui/LiveTypingWidget.h
    ${CMAKE_SOURCE_DIR}/cpp/src/ui/SettingsView.cpp
    ${CMAKE_SOURCE_DIR}/cpp/include/ui/SettingsView.h
    ${CMAKE_SOURCE_DIR}/cpp/src/ui/SplashView.cpp
    ${CMAKE_SOURCE_DIR}/cpp/include/ui/SplashView.h
    ${CMAKE_SOURCE_DIR}/cpp/src/ui/KeyboardWidget.cpp
    ${CMAKE_SOURCE_DIR}/cpp/include/ui/KeyboardWidget.h
)

target_include_directories(course_walk_tests
    PRIVATE
        ${CMAKE_SOURCE_DIR}/cpp/include
)

target_compile_definitions(course_walk_tests
    PRIVATE
        TYPING_RESOURCES_DIR="${CMAKE_SOURCE_DIR}/resources"
)

target_link_libraries(course_walk_tests
    PRIVATE
        typing_application
        typing_infrastructure
        typing_domain
        Qt6::Widgets
        Qt6::Svg
        Qt6::Test
)

add_test(NAME course_walk_tests COMMAND course_walk_tests)
set_tests_properties(course_walk_tests PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
)

add_executable(tmp_shots /tmp/claude-1000/-home-maverick-Documents-Repos-FlowType/79fba2f0-ef7f-4355-bfce-ff21a93e4a89/scratchpad/shots.cpp ${CMAKE_SOURCE_DIR}/cpp/src/ui/MainWindow.cpp ${CMAKE_SOURCE_DIR}/cpp/include/ui/MainWindow.h ${CMAKE_SOURCE_DIR}/cpp/src/ui/PracticeView.cpp ${CMAKE_SOURCE_DIR}/cpp/include/ui/PracticeView.h ${CMAKE_SOURCE_DIR}/cpp/src/ui/TeachingView.cpp ${CMAKE_SOURCE_DIR}/cpp/include/ui/TeachingView.h ${CMAKE_SOURCE_DIR}/cpp/src/ui/LessonCards.cpp ${CMAKE_SOURCE_DIR}/cpp/include/ui/LessonCards.h ${CMAKE_SOURCE_DIR}/cpp/src/ui/LessonListDelegate.cpp ${CMAKE_SOURCE_DIR}/cpp/include/ui/LessonListDelegate.h ${CMAKE_SOURCE_DIR}/cpp/src/ui/LiveTypingWidget.cpp ${CMAKE_SOURCE_DIR}/cpp/include/ui/LiveTypingWidget.h ${CMAKE_SOURCE_DIR}/cpp/src/ui/TypingViews.cpp ${CMAKE_SOURCE_DIR}/cpp/include/ui/TypingViews.h ${CMAKE_SOURCE_DIR}/cpp/src/ui/SettingsView.cpp ${CMAKE_SOURCE_DIR}/cpp/include/ui/SettingsView.h ${CMAKE_SOURCE_DIR}/cpp/src/ui/SplashView.cpp ${CMAKE_SOURCE_DIR}/cpp/include/ui/SplashView.h ${CMAKE_SOURCE_DIR}/cpp/src/ui/KeyboardWidget.cpp ${CMAKE_SOURCE_DIR}/cpp/include/ui/KeyboardWidget.h)
target_include_directories(tmp_shots PRIVATE ${CMAKE_SOURCE_DIR}/cpp/include)
target_compile_definitions(tmp_shots PRIVATE TYPING_RESOURCES_DIR="${CMAKE_SOURCE_DIR}/resources")
target_link_libraries(tmp_shots PRIVATE typing_application typing_infrastructure typing_domain Qt6::Widgets Qt6::Svg Qt6::Test)
