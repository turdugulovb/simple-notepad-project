cmake_minimum_required(VERSION 3.22)
project(notepad LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets PrintSupport)
qt_standard_project_setup()

qt_add_executable(
        notepad
        main.cpp
        main_window.h
        main_window.cpp
        text_transform.h
        notepad_exception.h
        sort.h
        spell_checker.h
        spell_checker_highlighter.h
        find_replace_dialog.ui
        word_frequency_dialog.ui
)

target_link_libraries(notepad PRIVATE Qt6::Widgets Qt6::PrintSupport)