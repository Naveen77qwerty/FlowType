find_package(Qt6 REQUIRED COMPONENTS Widgets Test)

add_executable(live_typing_widget_tests
    LiveTypingWidgetTest.cpp
    ${CMAKE_SOURCE_DIR}/cpp/ui/LiveTypingWidget.cpp
    ${CMAKE_SOURCE_DIR}/cpp/ui/LiveTypingWidget.h
)

target_include_directories(live_typing_widget_tests
    PRIVATE
        ${CMAKE_SOURCE_DIR}/cpp
)

target_link_libraries(live_typing_widget_tests
    PRIVATE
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
    ${CMAKE_SOURCE_DIR}/cpp/ui/LiveTypingWidget.cpp
    ${CMAKE_SOURCE_DIR}/cpp/ui/LiveTypingWidget.h
    ${CMAKE_SOURCE_DIR}/cpp/ui/PracticeView.cpp
    ${CMAKE_SOURCE_DIR}/cpp/ui/PracticeView.h
)

target_include_directories(practice_view_tests
    PRIVATE
        ${CMAKE_SOURCE_DIR}/cpp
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
    ${CMAKE_SOURCE_DIR}/cpp/ui/LiveTypingWidget.cpp
    ${CMAKE_SOURCE_DIR}/cpp/ui/LiveTypingWidget.h
    ${CMAKE_SOURCE_DIR}/cpp/ui/TeachingView.cpp
    ${CMAKE_SOURCE_DIR}/cpp/ui/TeachingView.h
)

target_include_directories(teaching_view_tests
    PRIVATE
        ${CMAKE_SOURCE_DIR}/cpp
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
    ${CMAKE_SOURCE_DIR}/cpp/ui/SettingsView.cpp
    ${CMAKE_SOURCE_DIR}/cpp/ui/SettingsView.h
)

target_include_directories(settings_view_tests
    PRIVATE
        ${CMAKE_SOURCE_DIR}/cpp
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
    ${CMAKE_SOURCE_DIR}/cpp/ui/MainWindow.cpp
    ${CMAKE_SOURCE_DIR}/cpp/ui/MainWindow.h
    ${CMAKE_SOURCE_DIR}/cpp/ui/PracticeView.cpp
    ${CMAKE_SOURCE_DIR}/cpp/ui/PracticeView.h
    ${CMAKE_SOURCE_DIR}/cpp/ui/TeachingView.cpp
    ${CMAKE_SOURCE_DIR}/cpp/ui/TeachingView.h
    ${CMAKE_SOURCE_DIR}/cpp/ui/LiveTypingWidget.cpp
    ${CMAKE_SOURCE_DIR}/cpp/ui/LiveTypingWidget.h
    ${CMAKE_SOURCE_DIR}/cpp/ui/SettingsView.cpp
    ${CMAKE_SOURCE_DIR}/cpp/ui/SettingsView.h
)

target_include_directories(main_window_accessibility_tests
    PRIVATE
        ${CMAKE_SOURCE_DIR}/cpp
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
        Qt6::Test
)

add_test(NAME main_window_accessibility_tests COMMAND main_window_accessibility_tests)
set_tests_properties(main_window_accessibility_tests PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
)
