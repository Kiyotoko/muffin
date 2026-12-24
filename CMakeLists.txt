cmake_minimum_required(VERSION 3.16)
project(Muffin VERSION 1.0 LANGUAGES C CXX)

set(CMAKE_INCLUDE_CURRENT_DIR ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

set(CMAKE_AUTOUIC_SEARCH_PATHS "${CMAKE_CURRENT_SOURCE_DIR}/ui")
set(app_icon_resource_windows "${CMAKE_CURRENT_SOURCE_DIR}/resources/icon.rc")

include(GNUInstallDirs)

find_package(Qt6 REQUIRED COMPONENTS
    Core
    Gui
    Widgets
    Svg
)

set(source_files
    include/AppButton.hpp
    include/AppPreview.hpp
    include/Config.hpp
    include/MainWindow.hpp
    include/Packages.hpp
    include/Reflector.hpp

    src/AppButton.cpp
    src/AppPreview.cpp
    src/Main.cpp
    src/MainWindow.cpp

    ui/AppButton.ui
    ui/AppPreview.ui
    ui/MainWindow.ui
)

if (WIN32)
    message(STATUS "Create executable with WIN32 support")
    qt_add_executable(Muffin WIN32
        ${source_files}
        ${app_icon_resource_windows}
    )
else()
    message(STATUS "Create executable")
    qt_add_executable(Muffin
        ${source_files}
    )
endif()

# Configure reflectcpp
set(REFLECTCPP_TOML ON)
set(REFLECTCPP_XML ON)

add_subdirectory( pugixml )
add_subdirectory( tomlplusplus )
add_subdirectory( reflect-cpp )

# Configure linkage for Muffin
target_include_directories(Muffin PRIVATE
    include
    ${tomlplusplus_tomlplusplus}
    ${reflectcpp}
)

# Include breeze
set(QT_VERSION Qt6 CACHE STRING "The Qt version framework to use (Qt5 or Qt6).")
set(BREEZE_EXTENSIONS all CACHE STRING "The extensions to include in our stylesheets.")
set(BREEZE_STYLES all CACHE STRING "The styles to include in our stylesheets.")

include(${CMAKE_CURRENT_SOURCE_DIR}/breeze.cmake)

target_link_libraries(Muffin PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    Qt6::Svg
    tomlplusplus::tomlplusplus
    reflectcpp::reflectcpp
    pugixml::pugixml
    breeze
)

# Ensure configuration of install RPATH for Muffin
set_target_properties(Muffin PROPERTIES
  INSTALL_RPATH_USE_LINK_PATH TRUE
)

# Installation steps for Muffin
install(TARGETS Muffin
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    COMPONENT Runtime
)

# Resources:
set(resource_files
    assets/icons/dark/delete.svg
    assets/icons/dark/install.svg
    assets/icons/dark/play.svg
    assets/icons/dark/refresh.svg
    assets/icons/dark/stop.svg
    assets/icons/dark/update.svg
    assets/icons/light/delete.svg
    assets/icons/light/install.svg
    assets/icons/light/play.svg
    assets/icons/light/refresh.svg
    assets/icons/light/stop.svg
    assets/icons/light/update.svg
    assets/icons/dark_mode.svg
    assets/icons/light_mode.svg
    assets/Muffin.toml
)

qt_add_resources(Muffin "resources"
    PREFIX
        "/"
    FILES
        ${resource_files}
)

install(TARGETS Muffin
    BUNDLE DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
