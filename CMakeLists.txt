cmake_minimum_required(VERSION 3.21)

project(LiteWeb VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE RelWithDebInfo)
endif()

option(BROWSER_BUILD_APP "Build the Qt app as well as the engine" ON)
option(BROWSER_WITH_ADBLOCK "Build the ad blocker from dependencies/adblockRust (needs cargo)" ON)

find_package(Threads REQUIRED)
find_package(nlohmann_json 3 REQUIRED)

# ---------------------------------------------------------------- the engine (no Qt)
# Everything under backend/ is plain C++20. It is built as its own library and does not link to Qt,
# so a Qt include in there fails to compile.
file(GLOB_RECURSE ENGINE_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_LIST_DIR}/backend/*.cpp")

add_library(browserengine STATIC ${ENGINE_SOURCES})
target_include_directories(browserengine PUBLIC "${CMAKE_CURRENT_LIST_DIR}/backend")
target_compile_definitions(browserengine PUBLIC BROWSER_VERSION="${PROJECT_VERSION}")
target_compile_options(browserengine PRIVATE -Wall -Wextra)
target_link_libraries(browserengine PUBLIC Threads::Threads)
# PRIVATE: only backend .cpp files can see it.
target_link_libraries(browserengine PRIVATE nlohmann_json::nlohmann_json)

# ---------------------------------------------------------------- the ad blocker (Rust)
# dependencies/adblockRust wraps brave/adblock-rust in a C interface and is built by cargo into a
# static library that only backend/common/adblock uses. Without cargo the browser still builds;
# the ad blocker then blocks nothing and Settings says so.
find_program(CARGO_EXECUTABLE cargo)
if(BROWSER_WITH_ADBLOCK AND CARGO_EXECUTABLE)
    set(ADBLOCK_DIR "${CMAKE_CURRENT_LIST_DIR}/dependencies/adblockRust")
    set(ADBLOCK_TARGET_DIR "${CMAKE_BINARY_DIR}/cargo")
    set(ADBLOCK_LIBRARY "${ADBLOCK_TARGET_DIR}/release/${CMAKE_STATIC_LIBRARY_PREFIX}adblock_rust${CMAKE_STATIC_LIBRARY_SUFFIX}")
    add_custom_command(
        OUTPUT "${ADBLOCK_LIBRARY}"
        COMMAND "${CARGO_EXECUTABLE}" build --release --manifest-path "${ADBLOCK_DIR}/Cargo.toml"
                --target-dir "${ADBLOCK_TARGET_DIR}"
        DEPENDS "${ADBLOCK_DIR}/Cargo.toml" "${ADBLOCK_DIR}/src/lib.rs"
        COMMENT "Building the ad blocker (cargo)"
        USES_TERMINAL)
    add_custom_target(adblock_rust_build DEPENDS "${ADBLOCK_LIBRARY}")
    add_library(adblock_rust STATIC IMPORTED)
    set_target_properties(adblock_rust PROPERTIES
        IMPORTED_LOCATION "${ADBLOCK_LIBRARY}"
        INTERFACE_INCLUDE_DIRECTORIES "${ADBLOCK_DIR}/include")
    add_dependencies(browserengine adblock_rust_build)
    target_link_libraries(browserengine PRIVATE adblock_rust ${CMAKE_DL_LIBS} m)
    target_compile_definitions(browserengine PRIVATE BROWSER_HAS_ADBLOCK=1)
    message(STATUS "Ad blocker: on (cargo found)")
else()
    message(STATUS "Ad blocker: off (cargo not found or BROWSER_WITH_ADBLOCK=OFF)")
endif()

# ---------------------------------------------------------------- the app
if(BROWSER_BUILD_APP)
    find_package(Qt6 REQUIRED COMPONENTS Quick QuickControls2 Network WebEngineQuick WebEngineCore WebChannel WebChannelQuick DBus)
    qt_standard_project_setup(REQUIRES 6.8)

    # wrapper/  : QObject classes that connect the engine to QML (any subfolders)
    # frontend/ : the QML files (any subfolders). File names must start with a capital letter and be
    #             unique across all subfolders.
    file(GLOB_RECURSE WRAPPER_SOURCES CONFIGURE_DEPENDS RELATIVE "${CMAKE_CURRENT_LIST_DIR}"
        "${CMAKE_CURRENT_LIST_DIR}/wrapper/*.cpp"
        "${CMAKE_CURRENT_LIST_DIR}/wrapper/*.h")

    file(GLOB_RECURSE FRONTEND_QML CONFIGURE_DEPENDS RELATIVE "${CMAKE_CURRENT_LIST_DIR}"
        "${CMAKE_CURRENT_LIST_DIR}/frontend/*.qml")

    set_source_files_properties(frontend/theme/Theme.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)
    set_source_files_properties(frontend/icons/Icons.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)

    qt_add_executable(liteweb
        main.cpp
    )

    qt_add_qml_module(liteweb
        URI WebBrowser
        QML_FILES
            Main.qml
            ${FRONTEND_QML}
        SOURCES
            ${WRAPPER_SOURCES}
    )

    target_include_directories(liteweb PRIVATE "${CMAKE_CURRENT_LIST_DIR}")

    # Qt's generated registration code includes the wrapper headers by bare file name,
    # so every folder under wrapper/ has to be on the include path.
    set(WRAPPER_DIRS "")
    foreach(f ${WRAPPER_SOURCES})
        get_filename_component(d "${CMAKE_CURRENT_LIST_DIR}/${f}" DIRECTORY)
        list(APPEND WRAPPER_DIRS "${d}")
    endforeach()
    list(REMOVE_DUPLICATES WRAPPER_DIRS)
    target_include_directories(liteweb PRIVATE ${WRAPPER_DIRS})

    # The stylesheet lite mode puts in place of a page's own (":/lite/lite.css").
    qt_add_resources(liteweb lite_resources PREFIX "/lite" BASE "${CMAKE_CURRENT_LIST_DIR}/resources/lite"
                     FILES resources/lite/lite.css)
    # uBlock Origin's scriptlet sources, laid out as its src/js/ (":/ublock/resources/scriptlets.js").
    file(GLOB_RECURSE UBLOCK_FILES RELATIVE "${CMAKE_CURRENT_LIST_DIR}" CONFIGURE_DEPENDS
         "${CMAKE_CURRENT_LIST_DIR}/dependencies/ublockScriptlets/*.js")
    qt_add_resources(liteweb ublock_resources PREFIX "/ublock" BASE "${CMAKE_CURRENT_LIST_DIR}/dependencies/ublockScriptlets"
                     FILES ${UBLOCK_FILES})
    # The GM functions put in front of user scripts that use them (":/userscripts/gmapi.js").
    qt_add_resources(liteweb userscript_resources PREFIX "/userscripts" BASE "${CMAKE_CURRENT_LIST_DIR}/wrapper/common/userScripts"
                     FILES wrapper/common/userScripts/gmapi.js)

    target_compile_options(liteweb PRIVATE -Wall -Wextra)
    target_link_libraries(liteweb PRIVATE Qt6::Quick Qt6::QuickControls2 Qt6::Network Qt6::WebEngineQuick Qt6::WebEngineCore Qt6::WebChannel Qt6::WebChannelQuick Qt6::DBus browserengine)

    # cmake --install: the program, its menu entry and its icon (install.sh uses these).
    include(GNUInstallDirs)
    install(TARGETS liteweb RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
    install(FILES LiteWeb.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
    install(FILES LiteWeb.svg DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)
endif()
