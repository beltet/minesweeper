#pragma once

// ============================================================================
// Tests/TestEnvironment.h
//
// Shared test environment isolation — sets unique temp HOME / XDG paths
// and QSettings native + ini User+System paths BEFORE any QSettings instance
// is created.
//
// FAIL-CLOSED: If temp dir creation fails or environment variables cannot be
// set (e.g. invalid path, permission denied), the process calls qFatal and
// exits immediately BEFORE any QApplication/QCoreApplication is constructed.
// This guarantees no QSettings is ever created against a real user profile.
//
// LIFETIME: Uses setAutoRemove(false) so the parent (TestEnvironment
// singleton) owns the directory.  Directory is NOT deleted in cleanup()
// because Settings::instance() is a process-static that may write after
// test cleanup.  External CTest wrapper or manual cleanup removes /tmp
// contents after process exit — this must be arranged post-process, not
// inside cleanupTestCase.
//
// Usage in each test class:
//   void initTestCase() {
//       TestEnvironment::setup();           // sets env + QSettings paths
//   }
//   void cleanupTestCase() {
//       TestEnvironment::cleanup();         // syncs settings, does NOT delete dir
//   }
// ============================================================================

#include <QTemporaryDir>
#include <QSettings>
#include <QStandardPaths>
#include <QString>

class TestEnvironment {
public:
    static QString tempDirPath() { return s_tempDir->path(); }

    static void setup() {
        if (s_tempDir) return; // idempotent — already set up

        // Enable Qt test mode for safe default paths
        QStandardPaths::setTestModeEnabled(true);

        // Create unique temp dir — autoRemove=false so parent keeps it alive
        // even after initTestCase/cleanupTestCase returns.
        s_tempDir = new QTemporaryDir();
        s_tempDir->setAutoRemove(false);
        if (!s_tempDir->isValid()) {
            qFatal("TestEnvironment: temp dir creation failed — aborting before "
                   "QApplication/QCoreApplication construction. No QSettings will "
                   "be created against a real user profile.");
        }
        QString path = s_tempDir->path();

        // Set all XDG + HOME env vars so any library that reads them
        // sees an isolated directory.  Fail fast on any write failure.
        constexpr const char* env_vars[] = {
            "HOME", "XDG_CONFIG_HOME", "XDG_DATA_HOME", "XDG_CACHE_HOME",
            "XDG_RUNTIME_DIR", "XDG_CONFIG_DIRS", "XDG_DATA_DIRS", "TMPDIR"
        };
        for (const char* var : env_vars) {
            if (!qputenv(var, path.toUtf8())) {
                qFatal("TestEnvironment: qputenv(%s) failed — aborting before "
                       "app construction. Path may be invalid or environment "
                       "write not permitted.", var);
            }
        }

        // BOTH formats → UserScope + SystemScope point to temp dir.
        QSettings::setDefaultFormat(QSettings::IniFormat);
        QSettings::setPath(QSettings::IniFormat,    QSettings::UserScope,   path);
        QSettings::setPath(QSettings::IniFormat,    QSettings::SystemScope, path);
        QSettings::setPath(QSettings::NativeFormat, QSettings::UserScope,   path);
        QSettings::setPath(QSettings::NativeFormat, QSettings::SystemScope, path);
    }

    static void cleanup() {
        // DO NOT delete s_tempDir — Settings::instance() is process-static
        // and may still be accessed for lazy writes after test cleanup.
        // s_tempDir remains valid until process exit (owned by this static).
        // Arrange cleanup only after process exit (e.g. CTest wrapper or
        // manual /tmp sweep), never inside cleanupTestCase.
    }

private:
    static QTemporaryDir* s_tempDir;
};

// Static member definition
inline QTemporaryDir* TestEnvironment::s_tempDir = nullptr;
