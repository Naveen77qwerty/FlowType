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
