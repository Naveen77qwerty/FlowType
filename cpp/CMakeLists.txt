add_subdirectory(domain)
add_subdirectory(application)
add_subdirectory(infrastructure)

qt_add_executable(typing_speed_tester
    app/main.cpp
    ui/MainWindow.h
    ui/MainWindow.cpp
)

target_include_directories(typing_speed_tester
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}
)

target_link_libraries(typing_speed_tester
    PRIVATE
        typing_domain
        Qt6::Widgets
)

set_target_properties(typing_speed_tester PROPERTIES
    OUTPUT_NAME "TypingSpeedTester"
    WIN32_EXECUTABLE TRUE
    MACOSX_BUNDLE TRUE
    MACOSX_BUNDLE_BUNDLE_NAME "Typing Speed Tester"
    MACOSX_BUNDLE_GUI_IDENTIFIER "org.typingspeedtester.app"
)
