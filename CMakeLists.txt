cmake_minimum_required(VERSION 3.21)

project(ws2tcp-local-gui VERSION 0.16.0 LANGUAGES CXX)

if(APPLE)
    enable_language(OBJCXX)
endif()

include(GNUInstallDirs)

if(MSVC)
    # RUNTIME_DEPENDENCY_SET excludes DLLs resolved from System32 below.  The
    # MSVC redistributable is available there on GitHub-hosted runners, so use
    # CMake's toolchain-aware discovery to bundle it explicitly instead of
    # requiring users to install the redistributable separately.
    set(CMAKE_INSTALL_SYSTEM_RUNTIME_LIBS_SKIP TRUE)
    include(InstallRequiredSystemLibraries)
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 REQUIRED COMPONENTS Network Widgets LinguistTools)

option(WS2TCP_LOCAL_FFI_AUTO_BUILD
    "Build ws2tcp-local-ffi with Cargo when no prebuilt FFI library is provided"
    ON)
set(WS2TCP_LOCAL_FFI_SOURCE_DIR
    "${CMAKE_CURRENT_LIST_DIR}/ws2tcp-local-ffi"
    CACHE PATH "Path to the ws2tcp-local-ffi Rust crate")
set(WS2TCP_LOCAL_FFI_INCLUDE_DIR
    "${CMAKE_CURRENT_LIST_DIR}/ws2tcp-local-ffi/include"
    CACHE PATH "Path to ws2tcp-local FFI headers")
set(WS2TCP_LOCAL_FFI_TARGET_DIR
    ""
    CACHE PATH "Cargo target directory for ws2tcp-local-ffi auto-build artifacts")
set(WS2TCP_LOCAL_FFI_LIBRARY
    ""
    CACHE FILEPATH "Path to the ws2tcp-local FFI static library")

function(ws2tcp_local_ffi_artifact profile out_library)
    if(WS2TCP_LOCAL_FFI_TARGET_DIR)
        set(artifact_dir "${WS2TCP_LOCAL_FFI_TARGET_DIR}/${profile}")
    else()
        set(artifact_dir "${WS2TCP_LOCAL_FFI_SOURCE_DIR}/target/${profile}")
    endif()

    if(WIN32)
        if(MSVC)
            set(library "${artifact_dir}/ws2tcp_local_ffi.lib")
        else()
            set(library "${artifact_dir}/libws2tcp_local_ffi.a")
        endif()
    else()
        set(library "${artifact_dir}/libws2tcp_local_ffi.a")
    endif()

    set("${out_library}" "${library}" PARENT_SCOPE)
endfunction()

if(NOT WS2TCP_LOCAL_FFI_LIBRARY)
    if(NOT WS2TCP_LOCAL_FFI_AUTO_BUILD)
        message(FATAL_ERROR "Set WS2TCP_LOCAL_FFI_LIBRARY or enable WS2TCP_LOCAL_FFI_AUTO_BUILD")
    endif()

    find_program(CARGO_EXECUTABLE cargo REQUIRED)

    if(NOT EXISTS "${WS2TCP_LOCAL_FFI_SOURCE_DIR}/Cargo.toml" OR
            NOT EXISTS "${WS2TCP_LOCAL_FFI_SOURCE_DIR}/ws2tcp-local-core/Cargo.toml")
        message(FATAL_ERROR
            "ws2tcp-local-ffi was not found at ${WS2TCP_LOCAL_FFI_SOURCE_DIR}. "
            "Run `git submodule update --init --recursive`, set "
            "WS2TCP_LOCAL_FFI_SOURCE_DIR to its source directory, or pass a prebuilt "
            "library with WS2TCP_LOCAL_FFI_LIBRARY.")
    endif()
    if(NOT EXISTS "${WS2TCP_LOCAL_FFI_INCLUDE_DIR}/ws2tcp_local_ffi.h" AND
            EXISTS "${WS2TCP_LOCAL_FFI_SOURCE_DIR}/include/ws2tcp_local_ffi.h")
        set(WS2TCP_LOCAL_FFI_INCLUDE_DIR
            "${WS2TCP_LOCAL_FFI_SOURCE_DIR}/include"
            CACHE PATH "Path to ws2tcp-local FFI headers" FORCE)
    endif()

    if(NOT EXISTS "${WS2TCP_LOCAL_FFI_INCLUDE_DIR}/ws2tcp_local_ffi.h")
        message(FATAL_ERROR
            "ws2tcp-local FFI header was not found. Set WS2TCP_LOCAL_FFI_INCLUDE_DIR.")
    endif()

    set(WS2TCP_LOCAL_FFI_CARGO_ENV
        "--unset=http_proxy"
        "--unset=https_proxy"
        "--unset=all_proxy"
        "--unset=HTTP_PROXY"
        "--unset=HTTPS_PROXY"
        "--unset=ALL_PROXY")
    if(WS2TCP_LOCAL_FFI_TARGET_DIR)
        list(APPEND WS2TCP_LOCAL_FFI_CARGO_ENV
            "CARGO_TARGET_DIR=${WS2TCP_LOCAL_FFI_TARGET_DIR}")
    endif()

    ws2tcp_local_ffi_artifact(debug WS2TCP_LOCAL_FFI_DEBUG_LIBRARY)
    ws2tcp_local_ffi_artifact(release WS2TCP_LOCAL_FFI_RELEASE_LIBRARY)

    # BYPRODUCTS tells generators such as Ninja that this target produces the
    # libraries, which do not exist yet in a fresh checkout.
    add_custom_target(ws2tcp_local_ffi_cargo_build
        COMMAND
            "${CMAKE_COMMAND}" -E env
                ${WS2TCP_LOCAL_FFI_CARGO_ENV}
                "${CARGO_EXECUTABLE}" build
                "$<$<OR:$<CONFIG:Release>,$<CONFIG:RelWithDebInfo>,$<CONFIG:MinSizeRel>>:--release>"
        BYPRODUCTS
            "${WS2TCP_LOCAL_FFI_DEBUG_LIBRARY}"
            "${WS2TCP_LOCAL_FFI_RELEASE_LIBRARY}"
        WORKING_DIRECTORY "${WS2TCP_LOCAL_FFI_SOURCE_DIR}"
        COMMENT "Building ws2tcp-local-ffi with Cargo")

    if(CMAKE_BUILD_TYPE MATCHES "^(Release|RelWithDebInfo|MinSizeRel)$")
        set(WS2TCP_LOCAL_FFI_LIBRARY "${WS2TCP_LOCAL_FFI_RELEASE_LIBRARY}")
    else()
        set(WS2TCP_LOCAL_FFI_LIBRARY "${WS2TCP_LOCAL_FFI_DEBUG_LIBRARY}")
    endif()
endif()

add_library(ws2tcp_local_ffi STATIC IMPORTED)
set_target_properties(ws2tcp_local_ffi PROPERTIES
    IMPORTED_LOCATION "${WS2TCP_LOCAL_FFI_LIBRARY}"
    INTERFACE_INCLUDE_DIRECTORIES "${WS2TCP_LOCAL_FFI_INCLUDE_DIR}")

if(WIN32)
    set_property(TARGET ws2tcp_local_ffi PROPERTY INTERFACE_LINK_LIBRARIES
        bcrypt
        advapi32
        kernel32
        ntdll
        userenv
        ws2_32
        dbghelp
        iphlpapi
        rpcrt4)
endif()

if(TARGET ws2tcp_local_ffi_cargo_build)
    set_target_properties(ws2tcp_local_ffi PROPERTIES
        IMPORTED_CONFIGURATIONS "DEBUG;RELEASE;RELWITHDEBINFO;MINSIZEREL"
        IMPORTED_LOCATION_DEBUG "${WS2TCP_LOCAL_FFI_DEBUG_LIBRARY}"
        IMPORTED_LOCATION_RELEASE "${WS2TCP_LOCAL_FFI_RELEASE_LIBRARY}"
        IMPORTED_LOCATION_RELWITHDEBINFO "${WS2TCP_LOCAL_FFI_RELEASE_LIBRARY}"
        IMPORTED_LOCATION_MINSIZEREL "${WS2TCP_LOCAL_FFI_RELEASE_LIBRARY}")
endif()

set(WS2TCP_LOCAL_GUI_SOURCES
    src/main.cpp
    src/CustomRules.cpp
    src/CustomRules.h
    src/MainWindow.cpp
    src/LearningDialog.cpp
    src/MainWindow.h
    src/SystemProxy.h
    src/UpdateDownloadDialog.cpp
    src/UpdateDownloadDialog.h
    src/UpstreamProxy.cpp
    src/UpstreamProxy.h
    src/resources.qrc)

if(WIN32)
    list(APPEND WS2TCP_LOCAL_GUI_SOURCES
        src/WindowsSystemProxy.cpp
        src/WindowsSystemProxy.h
        src/WslConfig.cpp
        src/WslConfig.h
        src/WslDistributions.h
        src/resources/app.rc)
endif()

if(APPLE)
    set(WS2TCP_LOCAL_MACOS_ICON
        "${CMAKE_CURRENT_SOURCE_DIR}/src/resources/app-icon.icns")
    set_source_files_properties("${WS2TCP_LOCAL_MACOS_ICON}" PROPERTIES
        MACOSX_PACKAGE_LOCATION "Resources")
    list(APPEND WS2TCP_LOCAL_GUI_SOURCES
        "${WS2TCP_LOCAL_MACOS_ICON}"
        src/MacPrivilegedHelperClient.h
        src/MacPrivilegedHelperClient.mm
        src/MacSystemProxy.cpp
        src/MacSystemProxy.h)
endif()

add_executable(ws2tcp-local-gui
    ${WS2TCP_LOCAL_GUI_SOURCES})

target_compile_definitions(ws2tcp-local-gui PRIVATE
    WS2TCP_LOCAL_VERSION="${PROJECT_VERSION}")

qt_add_translations(ws2tcp-local-gui
    TS_FILES translations/ws2tcp-local-gui_zh_CN.ts
    RESOURCE_PREFIX "/i18n")

if(APPLE)
    set(WS2TCP_MACOS_SIGNING_IDENTITY "-" CACHE STRING
        "Developer ID Application identity, or '-' for an ad-hoc signature")
    find_library(SYSTEM_CONFIGURATION_FRAMEWORK SystemConfiguration REQUIRED)
    find_library(SECURITY_FRAMEWORK Security REQUIRED)
    find_library(CORE_FOUNDATION_FRAMEWORK CoreFoundation REQUIRED)
    find_library(FOUNDATION_FRAMEWORK Foundation REQUIRED)
    find_library(SERVICE_MANAGEMENT_FRAMEWORK ServiceManagement REQUIRED)

    add_executable(ws2tcp-proxy-helper helper/MacProxyHelper.cpp)
    set_source_files_properties(helper/MacProxyHelper.cpp PROPERTIES
        LANGUAGE OBJCXX)
    target_link_libraries(ws2tcp-proxy-helper PRIVATE
        "${SYSTEM_CONFIGURATION_FRAMEWORK}"
        "${CORE_FOUNDATION_FRAMEWORK}")

    set_target_properties(ws2tcp-local-gui PROPERTIES
        MACOSX_BUNDLE TRUE
        MACOSX_BUNDLE_GUI_IDENTIFIER "com.uglykitty.ws2tcp-local"
        MACOSX_BUNDLE_BUNDLE_NAME "ws2tcp-local"
        MACOSX_BUNDLE_BUNDLE_VERSION "${PROJECT_VERSION}"
        MACOSX_BUNDLE_SHORT_VERSION_STRING "${PROJECT_VERSION}"
        MACOSX_BUNDLE_ICON_FILE "app-icon.icns"
        OUTPUT_NAME "ws2tcp-local")
    target_compile_definitions(ws2tcp-local-gui PRIVATE
        WS2TCP_SYSTEM_PROXY_AVAILABLE=1)
    target_link_libraries(ws2tcp-local-gui PRIVATE
        "${SYSTEM_CONFIGURATION_FRAMEWORK}"
        "${SECURITY_FRAMEWORK}"
        "${FOUNDATION_FRAMEWORK}"
        "${SERVICE_MANAGEMENT_FRAMEWORK}")
    add_dependencies(ws2tcp-local-gui ws2tcp-proxy-helper)
    add_custom_command(TARGET ws2tcp-local-gui POST_BUILD
        COMMAND "${CMAKE_COMMAND}" -E make_directory
            "$<TARGET_BUNDLE_DIR:ws2tcp-local-gui>/Contents/Library/HelperTools"
        COMMAND "${CMAKE_COMMAND}" -E make_directory
            "$<TARGET_BUNDLE_DIR:ws2tcp-local-gui>/Contents/Library/LaunchDaemons"
        COMMAND "${CMAKE_COMMAND}" -E copy
            "$<TARGET_FILE:ws2tcp-proxy-helper>"
            "$<TARGET_BUNDLE_DIR:ws2tcp-local-gui>/Contents/Library/HelperTools/ws2tcp-proxy-helper"
        COMMAND "${CMAKE_COMMAND}" -E copy
            "${CMAKE_CURRENT_SOURCE_DIR}/helper/com.uglykitty.ws2tcp-local.proxy-helper.plist"
            "$<TARGET_BUNDLE_DIR:ws2tcp-local-gui>/Contents/Library/LaunchDaemons/com.uglykitty.ws2tcp-local.proxy-helper.plist"
        COMMAND /usr/bin/codesign --force
            --sign "${WS2TCP_MACOS_SIGNING_IDENTITY}"
            "$<TARGET_BUNDLE_DIR:ws2tcp-local-gui>/Contents/Library/HelperTools/ws2tcp-proxy-helper"
        COMMAND /usr/bin/codesign --force
            --sign "${WS2TCP_MACOS_SIGNING_IDENTITY}"
            "$<TARGET_BUNDLE_DIR:ws2tcp-local-gui>"
        VERBATIM)
endif()

if(APPLE)
    set(WS2TCP_MACOS_DEPLOY_OPTIONS)
    if(NOT WS2TCP_MACOS_SIGNING_IDENTITY STREQUAL "-")
        list(APPEND WS2TCP_MACOS_DEPLOY_OPTIONS
            "-sign-for-notarization=${WS2TCP_MACOS_SIGNING_IDENTITY}")
    endif()
    qt_generate_deploy_app_script(
        TARGET ws2tcp-local-gui
        OUTPUT_SCRIPT WS2TCP_LOCAL_GUI_MACOS_DEPLOY_SCRIPT
        NO_PLUGINS
        NO_TRANSLATIONS
        DEPLOY_TOOL_OPTIONS ${WS2TCP_MACOS_DEPLOY_OPTIONS})
    configure_file(
        cmake/SignMacOS.cmake.in
        "${CMAKE_CURRENT_BINARY_DIR}/SignMacOS.cmake"
        @ONLY)
endif()

if(WIN32)
    target_compile_definitions(ws2tcp-local-gui PRIVATE
        WS2TCP_SYSTEM_PROXY_AVAILABLE=1)
    target_link_libraries(ws2tcp-local-gui PRIVATE wininet shell32 advapi32 ole32 uuid)
    set_target_properties(ws2tcp-local-gui PROPERTIES
        WIN32_EXECUTABLE "$<NOT:$<CONFIG:Debug>>")
endif()

target_link_libraries(ws2tcp-local-gui PRIVATE
    Qt6::Network
    Qt6::Widgets
    ws2tcp_local_ffi)

if(TARGET ws2tcp_local_ffi_cargo_build)
    add_dependencies(ws2tcp-local-gui ws2tcp_local_ffi_cargo_build)
endif()

if(WIN32)
    target_sources(ws2tcp-local-gui PRIVATE src/WindowsTunService.cpp)
    find_program(WS2TCP_SERVICE_CARGO cargo REQUIRED)
    set(WS2TCP_SERVICE_TARGET_DIR "${CMAKE_CURRENT_BINARY_DIR}/service-target" CACHE PATH "Cargo output for the TUN service")
    set(service_exe "${WS2TCP_SERVICE_TARGET_DIR}/release/ws2tcp-local-service.exe")
    add_custom_target(tun_service
        COMMAND "${WS2TCP_SERVICE_CARGO}" build --locked --release
            --manifest-path "${CMAKE_CURRENT_SOURCE_DIR}/service/Cargo.toml"
            --target-dir "${WS2TCP_SERVICE_TARGET_DIR}"
        BYPRODUCTS "${service_exe}"
        VERBATIM)
    add_dependencies(ws2tcp-local-gui tun_service)
    install(PROGRAMS "${service_exe}" DESTINATION "${CMAKE_INSTALL_BINDIR}")

    option(WS2TCP_BUNDLE_WINTUN "Include the pinned Wintun runtime and license" ON)
    set(WS2TCP_WINTUN_ARCHIVE "" CACHE FILEPATH "Local Wintun 0.14.1 ZIP for offline builds")
    if(WS2TCP_BUNDLE_WINTUN)
        if(CMAKE_VS_PLATFORM_NAME STREQUAL "ARM64" OR CMAKE_SYSTEM_PROCESSOR MATCHES "^(ARM64|arm64|aarch64)$")
            set(wintun_arch arm64)
        elseif(CMAKE_VS_PLATFORM_NAME STREQUAL "x64" OR CMAKE_SYSTEM_PROCESSOR MATCHES "^(AMD64|amd64|x86_64)$")
            set(wintun_arch amd64)
        else()
            message(FATAL_ERROR "Wintun packaging supports x64 and ARM64 only")
        endif()
        set(wintun_dir "${CMAKE_CURRENT_BINARY_DIR}/wintun/${wintun_arch}")
        set(wintun_args -Architecture "${wintun_arch}" -Destination "${wintun_dir}")
        if(WS2TCP_WINTUN_ARCHIVE)
            list(APPEND wintun_args -Archive "${WS2TCP_WINTUN_ARCHIVE}")
        endif()
        find_program(WS2TCP_POWERSHELL NAMES pwsh.exe powershell.exe REQUIRED)
        set(wintun_script "${WS2TCP_LOCAL_FFI_SOURCE_DIR}/ws2tcp-local-core/scripts/Install-Wintun.ps1")
        set(wintun_files "${wintun_dir}/wintun.dll" "${wintun_dir}/Wintun-LICENSE.txt")
        add_custom_command(OUTPUT ${wintun_files}
            COMMAND "${WS2TCP_POWERSHELL}" -NoProfile -ExecutionPolicy Bypass -File "${wintun_script}" ${wintun_args}
            DEPENDS "${wintun_script}" ${WS2TCP_WINTUN_ARCHIVE}
            VERBATIM)
        add_custom_target(stage_wintun DEPENDS ${wintun_files})
        add_dependencies(ws2tcp-local-gui stage_wintun)
        add_custom_command(TARGET ws2tcp-local-gui POST_BUILD
            COMMAND "${CMAKE_COMMAND}" -E copy_if_different ${wintun_files} "$<TARGET_FILE_DIR:ws2tcp-local-gui>"
            VERBATIM)
        install(FILES ${wintun_files} DESTINATION "${CMAKE_INSTALL_BINDIR}")
    endif()
    qt_generate_deploy_app_script(
        TARGET ws2tcp-local-gui
        OUTPUT_SCRIPT WS2TCP_LOCAL_GUI_DEPLOY_SCRIPT
        INCLUDE_PLUGINS qwindows
        NO_TRANSLATIONS
        NO_UNSUPPORTED_PLATFORM_ERROR)
endif()

install(TARGETS ws2tcp-local-gui
    RUNTIME_DEPENDENCY_SET ws2tcp-local-gui-runtime-deps
    BUNDLE DESTINATION .
    RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}")

if(NOT APPLE)
    if(MSVC)
        install(PROGRAMS ${CMAKE_INSTALL_SYSTEM_RUNTIME_LIBS}
            DESTINATION "${CMAKE_INSTALL_BINDIR}")
    endif()

    install(FILES data/ws2tcp-local-gui.desktop
        DESTINATION "${CMAKE_INSTALL_DATADIR}/applications")

    install(FILES src/resources/app-icon.png
        RENAME ws2tcp-local-gui.png
        DESTINATION "${CMAKE_INSTALL_DATADIR}/icons/hicolor/256x256/apps")

    install(RUNTIME_DEPENDENCY_SET ws2tcp-local-gui-runtime-deps
        DIRECTORIES
            "$<TARGET_FILE_DIR:Qt6::Core>"
            "$<TARGET_FILE_DIR:Qt6::Gui>"
            "$<TARGET_FILE_DIR:Qt6::Widgets>"
        PRE_EXCLUDE_REGEXES
            "api-ms-"
            "ext-ms-"
        POST_EXCLUDE_REGEXES
            ".*[\\\\/]system32[\\\\/].*"
        LIBRARY DESTINATION "${CMAKE_INSTALL_LIBDIR}"
        RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}")
endif()

if(APPLE)
    install(SCRIPT "${WS2TCP_LOCAL_GUI_MACOS_DEPLOY_SCRIPT}")
    get_target_property(QT_COCOA_PLUGIN
        Qt6::QCocoaIntegrationPlugin IMPORTED_LOCATION)
    file(REAL_PATH "${QT_COCOA_PLUGIN}" QT_COCOA_PLUGIN_REAL_PATH)
    install(FILES "${QT_COCOA_PLUGIN_REAL_PATH}"
        DESTINATION "ws2tcp-local.app/Contents/PlugIns/platforms")
    get_target_property(QT_MAC_STYLE_PLUGIN
        Qt6::QMacStylePlugin IMPORTED_LOCATION)
    file(REAL_PATH "${QT_MAC_STYLE_PLUGIN}" QT_MAC_STYLE_PLUGIN_REAL_PATH)
    install(FILES "${QT_MAC_STYLE_PLUGIN_REAL_PATH}"
        DESTINATION "ws2tcp-local.app/Contents/PlugIns/styles")
    install(SCRIPT "${CMAKE_CURRENT_BINARY_DIR}/SignMacOS.cmake")
endif()

if(WIN32)
    install(CODE "
if(IS_ABSOLUTE \"\${CMAKE_INSTALL_PREFIX}\")
    set(QT_DEPLOY_PREFIX \"\$ENV{DESTDIR}\${CMAKE_INSTALL_PREFIX}\")
else()
    get_filename_component(QT_DEPLOY_PREFIX \"\$ENV{DESTDIR}\${CMAKE_INSTALL_PREFIX}\" ABSOLUTE)
endif()
include(\"${WS2TCP_LOCAL_GUI_DEPLOY_SCRIPT}\")
")
endif()

if(WIN32)
    set(CPACK_GENERATOR "NSIS")
    set(CPACK_PACKAGE_NAME "ws2tcp-local")
    set(CPACK_PACKAGE_VENDOR "ws2tcp-local")
    set(CPACK_PACKAGE_DESCRIPTION_SUMMARY
        "Local WebSocket-to-TCP proxy")
    if(CMAKE_SYSTEM_PROCESSOR MATCHES "^(ARM64|arm64|aarch64)$")
        set(WS2TCP_WINDOWS_ARCH "win-arm64")
    else()
        set(WS2TCP_WINDOWS_ARCH "win-x64")
    endif()
    set(CPACK_PACKAGE_FILE_NAME
        "ws2tcp-local-gui-${PROJECT_VERSION}-${WS2TCP_WINDOWS_ARCH}")
    set(CPACK_PACKAGE_INSTALL_DIRECTORY
        "ws2tcp-local")
    set(CPACK_PACKAGE_EXECUTABLES
        "ws2tcp-local-gui" "ws2tcp-local")
    set(CPACK_CREATE_DESKTOP_LINKS
        "ws2tcp-local-gui")
    set(CPACK_RESOURCE_FILE_LICENSE
        "${CMAKE_CURRENT_LIST_DIR}/LICENSE")
    set(CPACK_NSIS_MUI_ICON
        "${CMAKE_CURRENT_LIST_DIR}/src/resources/app-icon.ico")
    set(CPACK_NSIS_MUI_UNIICON
        "${CMAKE_CURRENT_LIST_DIR}/src/resources/app-icon.ico")
    set(CPACK_NSIS_DISPLAY_NAME
        "ws2tcp-local")
    set(CPACK_NSIS_PACKAGE_NAME
        "ws2tcp-local")
    set(CPACK_NSIS_INSTALLED_ICON_NAME
        "${CMAKE_INSTALL_BINDIR}\\\\ws2tcp-local-gui.exe")
    set(CPACK_NSIS_ENABLE_UNINSTALL_BEFORE_INSTALL ON)
    set(CPACK_NSIS_MODIFY_PATH ON)
    set(CPACK_PROJECT_CONFIG_FILE
        "${CMAKE_CURRENT_LIST_DIR}/cmake/CPackOptions.cmake")

    include(CPack)
endif()

if(APPLE)
    set(CPACK_GENERATOR "DragNDrop")
    set(CPACK_PACKAGE_NAME "ws2tcp-local")
    set(CPACK_PACKAGE_VENDOR "ws2tcp-local")
    set(CPACK_PACKAGE_DESCRIPTION_SUMMARY
        "Local WebSocket-to-TCP proxy")
    set(CPACK_PACKAGE_FILE_NAME
        "ws2tcp-local-gui-${PROJECT_VERSION}-macos-${CMAKE_SYSTEM_PROCESSOR}")
    set(CPACK_DMG_VOLUME_NAME "ws2tcp-local ${PROJECT_VERSION}")
    set(CPACK_DMG_FORMAT "UDZO")
    set(CPACK_RESOURCE_FILE_LICENSE
        "${CMAKE_CURRENT_LIST_DIR}/LICENSE")

    include(CPack)
endif()

option(WS2TCP_BUILD_TUN_SMOKE "Build the privileged GUI TUN smoke test for disposable VMs" OFF)
if(WS2TCP_BUILD_TUN_SMOKE AND (WIN32 OR CMAKE_SYSTEM_NAME STREQUAL "Linux"))
    find_package(Qt6 REQUIRED COMPONENTS Test)
    set(smoke_sources ${WS2TCP_LOCAL_GUI_SOURCES})
    list(REMOVE_ITEM smoke_sources src/main.cpp)
    add_executable(tun-smoke tests/TunSmoke.cpp ${smoke_sources})
    target_include_directories(tun-smoke PRIVATE src)
    target_link_libraries(tun-smoke PRIVATE Qt6::Network Qt6::Widgets Qt6::Test ws2tcp_local_ffi)
    if(WIN32)
        target_compile_definitions(tun-smoke PRIVATE WS2TCP_SYSTEM_PROXY_AVAILABLE=1)
        target_sources(tun-smoke PRIVATE src/WindowsTunService.cpp)
        target_link_libraries(tun-smoke PRIVATE wininet shell32 advapi32 ole32 uuid)
    endif()
    add_dependencies(tun-smoke ws2tcp-local-gui)
endif()
