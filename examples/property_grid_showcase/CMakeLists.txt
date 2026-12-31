set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

find_package(QT NAMES Qt6 Qt5 COMPONENTS Core Widgets REQUIRED)
find_package(Qt${QT_VERSION_MAJOR} COMPONENTS Core Widgets REQUIRED)

add_executable(property_grid_showcase
    resources.qrc
    main.cpp
)

target_link_libraries(property_grid_showcase
    PRIVATE
        PM::PropertyGrid
)

add_test(
    NAME property_grid_showcase
    COMMAND property_grid_showcase
)

set_tests_properties(property_grid_showcase PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
)

_pm_configure_test(property_grid_showcase)