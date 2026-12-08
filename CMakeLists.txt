cmake_minimum_required(VERSION 3.16)
project(BeyondTheClassroom LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Lets Qt process classes that use Q_OBJECT (none right now, but needed if you add signals).
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets)

add_executable(BeyondTheClassroom
    src/main.cpp
    src/Data.h
    src/Data.cpp
    src/MainWindow.h
    src/MainWindow.cpp
    src/Pages.h
    src/Pages.cpp
)

target_link_libraries(BeyondTheClassroom PRIVATE Qt6::Widgets)

# Tell the program where the data/ folder is, so it works no matter where you run it from.
target_compile_definitions(BeyondTheClassroom PRIVATE DATA_FOLDER="${CMAKE_SOURCE_DIR}/data")
