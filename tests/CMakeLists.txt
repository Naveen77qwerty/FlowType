if(MSVC)
    # See DisableCrashDialogs.h: a failed check must fail the test, not wait for someone to click a window.
    add_compile_options(/FI"${CMAKE_CURRENT_SOURCE_DIR}/DisableCrashDialogs.h")
endif()

add_subdirectory(domain)
add_subdirectory(application)
add_subdirectory(ui)
