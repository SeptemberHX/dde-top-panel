add_executable(panel-regression regression.cpp ../frame/util/CustomSettings.cpp ../frame/panel/TrayHosts.cpp)
target_include_directories(panel-regression PRIVATE ../frame)
target_link_libraries(panel-regression PRIVATE Qt6::Widgets Qt6::DBus PkgConfig::DESKTOP)
add_test(NAME panel-regression COMMAND panel-regression)
set_tests_properties(panel-regression PROPERTIES TIMEOUT 15 SKIP_RETURN_CODE 77)

add_executable(menu-regression menu.cpp ../appmenu/dbusmenuimporter.cpp
    ../appmenu/dbusmenutypes_p.cpp ../appmenu/dbusmenushortcut_p.cpp
    ../appmenu/dbusmenu_interface.cpp ../appmenu/utils.cpp)
target_include_directories(menu-regression PRIVATE ../appmenu)
target_link_libraries(menu-regression PRIVATE Qt6::Widgets Qt6::DBus PkgConfig::DESKTOP)
add_test(NAME menu-regression COMMAND dbus-run-session -- $<TARGET_FILE:menu-regression>)
set_tests_properties(menu-regression PROPERTIES TIMEOUT 10 ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_SCALE_FACTOR=2")
