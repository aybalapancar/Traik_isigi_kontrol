cmake_minimum_required(VERSION 3.16)

project(TrafficLightSimGUI VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Charts)

set(PROJECT_SOURCES
    main.cpp
    mainwindow.cpp
    mainwindow.h
    comparisonwindow.cpp
    comparisonwindow.h
    simulationstats.h
    mainwindow.ui
    comparisonwindow.ui
)

qt_add_executable(TrafficLightSimGUI
    MANUAL_FINALIZATION
    ${PROJECT_SOURCES}
)

target_link_libraries(TrafficLightSimGUI
    PRIVATE
    Qt6::Widgets
    Qt6::Charts
)

qt_finalize_executable(TrafficLightSimGUI)
