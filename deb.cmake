set(_VERSION_MAJOR 0)
set(_VERSION_MINOR 6)
set(_VERSION_PATCH 8)

set(CPACK_GENERATOR "DEB")

############下面是设置debian/control文件中的内容

# 设置版本信息
set(CPACK_PACKAGE_VERSION_MAJOR "${_VERSION_MAJOR}")
set(CPACK_PACKAGE_VERSION_MINOR "${_VERSION_MINOR}")
set(CPACK_PACKAGE_VERSION_PATCH "${_VERSION_PATCH}")

# 设置安装包的包名，打好的包将会是packagename-version-linux.debian，如果不设置，默认是工程名
set(CPACK_PACKAGE_NAME "dde-top-panel")

# 设置程序名，就是程序安装后的名字
 set(CPACK_DEBIAN_PACKAGE_NAME "dde-top-panel")

# 设置架构
set(CPACK_DEBIAN_PACKAGE_ARCHITECTURE "amd64")

set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS ON)
set(CPACK_DEBIAN_FILE_NAME DEB-DEFAULT)
set(CPACK_DEBIAN_PACKAGE_RELEASE "13deepin25")
set(CPACK_DEBIAN_PACKAGE_DEPENDS "dde-tray-loader, libqt6svg6, dde-launchpad")
set(CPACK_DEBIAN_PACKAGE_RECOMMENDS "dock-network-plugin")
set(CPACK_DEBIAN_PACKAGE_SUGGESTS "dde-globalmenu-service")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Top panel for Deepin Desktop Environment on X11")
set(CPACK_STRIP_FILES ON)

# 设置section
set(CPACK_DEBIAN_PACKAGE_SECTION "utils")

# 设置priority
set(CPACK_DEBIAN_PACKAGE_PRIORITY "Optional")

# 设置description
set(CPACK_PACKAGE_DESCRIPTION "DDE Top Panel is a top bar supporting the global menu for Deepin on X11")

# 设置联系方式
set(CPACK_PACKAGE_CONTACT "september_hx@outlook.com")

# 设置维护人
set(CPACK_DEBIAN_PACKAGE_MAINTAINER "SeptemberHX")

set(DOCS_DIR ${CMAKE_SOURCE_DIR}/debian/doc)

# 压缩 changelog
include(GNUInstallDirs)

add_custom_command(
    OUTPUT "${CMAKE_BINARY_DIR}/changelog.gz"
    COMMAND gzip -cn9 "${DOCS_DIR}/changelog" > "${CMAKE_BINARY_DIR}/changelog.gz"
    WORKING_DIRECTORY "${DOCS_DIR}"
    DEPENDS "${DOCS_DIR}/changelog"
    COMMENT "Compressing changelog"
)

add_custom_target(changelog ALL DEPENDS "${CMAKE_BINARY_DIR}/changelog.gz")

install(TARGETS dde-top-panel RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES ${CMAKE_SOURCE_DIR}/xml/com.deepin.dde.toppanel.gschema.xml DESTINATION ${CMAKE_INSTALL_DATADIR}/glib-2.0/schemas)
install(FILES ${CMAKE_SOURCE_DIR}/dde-top-panel.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
install(DIRECTORY ${CMAKE_BINARY_DIR}/translations DESTINATION ${CMAKE_INSTALL_DATADIR}/dde-top-panel)


# 最后把我们的changelog等东西也加进来，project是你的工程名
install(FILES ${CMAKE_BINARY_DIR}/changelog.gz ${DOCS_DIR}/copyright DESTINATION ${CMAKE_INSTALL_DOCDIR})
