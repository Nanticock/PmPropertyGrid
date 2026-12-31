set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

find_package(QT NAMES Qt6 Qt5 COMPONENTS Core Widgets REQUIRED)
find_package(Qt${QT_VERSION_MAJOR} COMPONENTS Core Widgets REQUIRED)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Core)

add_executable(object_property_grid
    main.cpp
    MainWindow.h
    MainWindow.cpp
    MainWindow.ui
    resources.qrc
    ObjectPropertyGrid/ObjectPropertyGrid.h
    ObjectPropertyGrid/ObjectPropertyGrid.cpp
)

target_link_libraries(object_property_grid
    PRIVATE
        PM::PropertyGrid
)

add_test(
    NAME object_property_grid
    COMMAND object_property_grid
)

set_tests_properties(object_property_grid PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
)

_pm_configure_test(object_property_grid)