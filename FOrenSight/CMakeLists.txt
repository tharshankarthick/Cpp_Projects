cmake_minimum_required(VERSION 3.19)
project(ForenSight VERSION 2.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Sql Concurrent Test)

add_library(core STATIC
    src/core/Evidence.cpp
    src/core/Exif.cpp
    src/database/Database.cpp
    src/reports/Report.cpp
)
target_include_directories(core PUBLIC src)
target_link_libraries(core PUBLIC Qt6::Core Qt6::Gui Qt6::Sql)

set(UI_SOURCES
    src/ui/MainWindow.cpp
    src/ui/MainWindow.h
    src/ui/Layout.cpp
    src/ui/Tools.cpp
    src/ui/Extras.cpp
    src/ui/CaseDialog.cpp
    src/ui/CaseDialog.h
    src/ui/Theme.h
)

add_executable(ForenSight WIN32 src/main.cpp ${UI_SOURCES})
target_link_libraries(ForenSight PRIVATE core Qt6::Widgets Qt6::Concurrent)

enable_testing()

add_executable(tests_core tests/test_core.cpp)
target_link_libraries(tests_core PRIVATE core Qt6::Test)
add_test(NAME core COMMAND tests_core)

add_executable(tests_ui tests/test_ui.cpp ${UI_SOURCES})
target_link_libraries(tests_ui PRIVATE core Qt6::Widgets Qt6::Concurrent Qt6::Test)
add_test(NAME ui COMMAND tests_ui -platform offscreen)
