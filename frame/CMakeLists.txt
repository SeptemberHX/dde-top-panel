file(GLOB WIDGETS CONFIGURE_DEPENDS ../widgets/*.cpp)
file(GLOB MENUS CONFIGURE_DEPENDS ../appmenu/*.cpp)
add_executable(dde-top-panel main.cpp frame.qrc util/CustomSettings.cpp util/XUtils.cpp
    panel/TrayHosts.cpp ${WIDGETS} ${MENUS})
target_include_directories(dde-top-panel PRIVATE . util ../widgets)
target_link_libraries(dde-top-panel PRIVATE Qt6::Widgets Qt6::DBus Qt6::Svg PkgConfig::DESKTOP)
