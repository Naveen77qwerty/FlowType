find_package(Qt6 REQUIRED COMPONENTS Widgets Test)

# Each test links the shared typing_ui library, so the UI is compiled once for the whole suite. Tests that open the
# whole window (WITH_MAIN_WINDOW) also compile MainWindow.cpp, with TYPING_RESOURCES_DIR set so they find the lesson
# content in the source folder. Tests that read lesson files directly (WITH_RESOURCES_DIR) get the same definition.
function(flowtype_ui_test target source)
    cmake_parse_arguments(ARG "WITH_MAIN_WINDOW;WITH_RESOURCES_DIR" "" "" ${ARGN})
    set(sources ${source})
    if(ARG_WITH_MAIN_WINDOW)
        list(APPEND sources
            ${CMAKE_SOURCE_DIR}/cpp/src/ui/MainWindow.cpp
            ${CMAKE_SOURCE_DIR}/cpp/include/ui/MainWindow.h
        )
    endif()
    add_executable(${target} ${sources})
    target_link_libraries(${target} PRIVATE typing_ui Qt6::Test)
    if(ARG_WITH_MAIN_WINDOW OR ARG_WITH_RESOURCES_DIR)
        target_compile_definitions(${target} PRIVATE TYPING_RESOURCES_DIR="${CMAKE_SOURCE_DIR}/resources")
    endif()
    add_test(NAME ${target} COMMAND ${target})
    set(environment "QT_QPA_PLATFORM=offscreen")
    if(UNIX AND NOT APPLE)
        list(APPEND environment "FONTCONFIG_FILE=${CMAKE_CURRENT_SOURCE_DIR}/fontconfig-grayscale.conf")
    endif()
    set_tests_properties(${target} PROPERTIES ENVIRONMENT "${environment}")
    # The default is 1500 seconds; course_walk_tests alone takes minutes (it plays every lesson of the course three
    # times over), and a Debug build on Windows is several times slower than on Linux.
    set_tests_properties(${target} PROPERTIES TIMEOUT 2400)
endfunction()

flowtype_ui_test(live_typing_widget_tests LiveTypingWidgetTest.cpp)
flowtype_ui_test(practice_view_tests PracticeViewTest.cpp)
flowtype_ui_test(teaching_view_tests TeachingViewTest.cpp WITH_RESOURCES_DIR)
flowtype_ui_test(settings_view_tests SettingsViewTest.cpp)
flowtype_ui_test(main_window_accessibility_tests MainWindowAccessibilityTest.cpp WITH_MAIN_WINDOW)
flowtype_ui_test(typing_views_tests TypingViewsTest.cpp)
flowtype_ui_test(theme_tests ThemeTest.cpp)
flowtype_ui_test(keyboard_widget_tests KeyboardWidgetTest.cpp)
flowtype_ui_test(keyboard_panel_tests KeyboardPanelTest.cpp)
flowtype_ui_test(lesson_cards_tests LessonCardsTest.cpp)
flowtype_ui_test(monochrome_render_tests MonochromeRenderTest.cpp)
flowtype_ui_test(home_navigation_tests HomeNavigationTest.cpp WITH_MAIN_WINDOW)
flowtype_ui_test(course_walk_tests CourseWalkTest.cpp WITH_MAIN_WINDOW)

# Header-only widget: needs nothing from the library.
add_executable(typewriter_tests
    TypewriterTest.cpp
    ${CMAKE_SOURCE_DIR}/cpp/include/ui/TypewriterText.h
)
target_include_directories(typewriter_tests PRIVATE ${CMAKE_SOURCE_DIR}/cpp/include)
target_link_libraries(typewriter_tests PRIVATE Qt6::Widgets Qt6::Test)
add_test(NAME typewriter_tests COMMAND typewriter_tests)
set_tests_properties(typewriter_tests PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
