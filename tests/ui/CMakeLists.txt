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
