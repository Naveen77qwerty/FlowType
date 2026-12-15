#pragma once

// Included into every test on Windows (compiler option /FI, see tests/CMakeLists.txt). A failed assert() in a Debug
// build normally opens an "Abort, Retry, Ignore" window and waits for a click. On an unattended machine (CI) that
// hangs the run for hours; with this, the test just prints the failed check to stderr and stops.
#ifdef _MSC_VER
#include <crtdbg.h>
#include <cstdlib>

namespace {
struct DisableCrashDialogs {
    DisableCrashDialogs() {
        _set_abort_behavior(0, _WRITE_ABORT_MSG | _CALL_REPORTFAULT);
        _set_error_mode(_OUT_TO_STDERR);
        _CrtSetReportMode(_CRT_WARN, _CRTDBG_MODE_FILE);
        _CrtSetReportFile(_CRT_WARN, _CRTDBG_FILE_STDERR);
        _CrtSetReportMode(_CRT_ERROR, _CRTDBG_MODE_FILE);
        _CrtSetReportFile(_CRT_ERROR, _CRTDBG_FILE_STDERR);
        _CrtSetReportMode(_CRT_ASSERT, _CRTDBG_MODE_FILE);
        _CrtSetReportFile(_CRT_ASSERT, _CRTDBG_FILE_STDERR);
    }
};
const DisableCrashDialogs disableCrashDialogs;
}  // namespace
#endif
