# ---- Unit tests ----

add_executable(test_difficulty test_difficulty.cpp)
target_link_libraries(test_difficulty PRIVATE Qt6::Test minesweeper_core)
target_include_directories(test_difficulty PRIVATE ../src/core)
add_test(NAME test_difficulty COMMAND test_difficulty)
set_tests_properties(test_difficulty PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

add_executable(test_board test_board.cpp)
target_link_libraries(test_board PRIVATE Qt6::Test minesweeper_core)
target_include_directories(test_board PRIVATE ../src/core)
add_test(NAME test_board COMMAND test_board)
set_tests_properties(test_board PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

add_executable(test_engine test_engine.cpp)
target_link_libraries(test_engine PRIVATE Qt6::Test minesweeper_core)
target_include_directories(test_engine PRIVATE ../src/core)
add_test(NAME test_engine COMMAND test_engine)
set_tests_properties(test_engine PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

# ---- Render test ----
add_executable(test_render test_render.cpp)
target_link_libraries(test_render PRIVATE Qt6::Test Qt6::Widgets minesweeper_core minesweeper_ui)
target_include_directories(test_render PRIVATE ../src/core ../src/ui)
add_test(NAME test_render COMMAND test_render)
set_tests_properties(test_render PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

# ---- UI interaction test ----
add_executable(test_ui test_ui.cpp)
target_link_libraries(test_ui PRIVATE Qt6::Test Qt6::Widgets minesweeper_core minesweeper_ui)
target_include_directories(test_ui PRIVATE ../src/core ../src/ui ../src/app)
add_test(NAME test_ui COMMAND test_ui)
set_tests_properties(test_ui PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
