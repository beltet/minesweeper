// ============================================================================
// Tests/tests_main.cpp
//
// Shared custom main entry point for all UI test binaries.
//
// PURPOSE:
//   - Set up isolated temp environment (HOME, XDG_*, QSettings paths)
//     BEFORE QApplication (or QCoreApplication) is created, so the
//     QSettings singleton reads the correct paths from the start.
//   - This ensures each test process gets a clean temp directory with no
//     interference from the real user's settings or from other processes.
//
// USAGE:
//   Each UI test file (test_ui.cpp, test_fixes.cpp, test_render.cpp):
//     1. Remove QTEST_MAIN(TestName)
//     2. Add:  extern int tests_main(int argc, char** argv);
//     3. Add:  QTEST_MAIN(TestName)  →  replaced by tests_main() below
//
// CORE TESTS (test_difficulty, test_board, test_engine):
//   Keep QTEST_MAIN — they don't touch QSettings or Qt UI.
// ============================================================================

#include "TestEnvironment.h"
#include <QApplication>
#include <QTest>

// Forward declaration provided by each UI test file.
// The test class must be fully defined (with all slots) before this link.
class QObject;

// Each UI test file provides a forward declaration:
//   class TestName;
// And declares: extern int tests_main(int argc, char** argv);
// We define it here. The actual test class name is passed via the caller.

// This file is compiled ONCE per test binary alongside that test's .cpp.
// Each test binary defines its own class and calls this main.
// The test binary's .cpp must define the function below.
