cmake_minimum_required(VERSION 3.21)
project(Minesweeper VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTOMOC ON)
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wextra")

find_package(Qt6 REQUIRED COMPONENTS Widgets)

qt_standard_project_setup()

# ---- Core library (Qt-free, stdlib only) ----
add_library(minesweeper_core STATIC
    src/core/Difficulty.cpp
    src/core/Board.cpp
    src/core/GameEngine.cpp
)
target_include_directories(minesweeper_core PUBLIC src/core)
# Core är helt fri från Qt — ingen länkning behövs.

# ---- UI library ----
add_library(minesweeper_ui STATIC
    src/ui/Theme.h
    src/ui/Bevel.h
    src/ui/Bevel.cpp
    src/ui/DigitDisplay.h
    src/ui/DigitDisplay.cpp
    src/ui/SmileyButton.h
    src/ui/SmileyButton.cpp
    src/ui/TilePainter.h
    src/ui/TilePainter.cpp
    src/ui/GameRenderer.h
    src/ui/GameRenderer.cpp
    src/ui/MainWindow.h
    src/ui/MainWindow.cpp
    src/app/Settings.h
    src/app/Settings.cpp
    src/app/CustomDialog.h
    src/app/CustomDialog.cpp
)
target_include_directories(minesweeper_ui PUBLIC src/ui src/app)
target_link_libraries(minesweeper_ui PRIVATE Qt6::Widgets minesweeper_core)

# ---- App ----
add_executable(minesweeper
    src/main.cpp
)
target_link_libraries(minesweeper PRIVATE Qt6::Widgets minesweeper_core minesweeper_ui)

# ---- Installation (G1) ----
include(GNUInstallDirs)
install(TARGETS minesweeper RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES
    README.md
    docs/UI_SPEC.md
    KNOWN_LIMITATIONS.md
    DESTINATION ${CMAKE_INSTALL_DOCDIR}
)

# ---- Tests (kräver Qt6::Test) ----
option(BUILD_TESTING "Build unit tests" ON)
if(BUILD_TESTING)
    find_package(Qt6 REQUIRED COMPONENTS Test)
    enable_testing()
    add_subdirectory(tests)
endif()
