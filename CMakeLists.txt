cmake_minimum_required(VERSION 3.16)

project(RestaurantManager VERSION 0.1 LANGUAGES CXX)

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Sql Charts)

set(PROJECT_SOURCES
    main.cpp
    mainwindow.cpp
    mainwindow.h
    mainwindow.ui
    tableutils.h
    menuwidget.h
    menuwidget.cpp
    menuwidget.ui
    orderswidget.h
    orderswidget.cpp
    orderswidget.ui
    reportwidget.h
    reportwidget.cpp
    reportwidget.ui
)

qt_add_executable(RestaurantManager
    MANUAL_FINALIZATION
    ${PROJECT_SOURCES}
)

target_link_libraries(RestaurantManager PRIVATE Qt6::Widgets Qt6::Sql Qt6::Charts)

set_target_properties(RestaurantManager PROPERTIES
    WIN32_EXECUTABLE TRUE
)

qt_finalize_executable(RestaurantManager)
