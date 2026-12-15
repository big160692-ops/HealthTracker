cmake_minimum_required(VERSION 3.16)
project(HealthTracker LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

# Platform-specific settings
if(WIN32)
    # Windows: use WIN32 to hide console window
    set(HEALTHTRACKER_WIN32 TRUE)
else()
    # Linux/macOS: no special executable flag needed
    set(HEALTHTRACKER_WIN32 FALSE)
endif()

find_package(Qt6 6.2 REQUIRED COMPONENTS Widgets Network Svg)

# Optionally embed the standalone Python API executable (built by
# build_python_api.py into embedded/) as a Qt resource, so the finished
# build is a single HealthTracker executable. At runtime the UI extracts
# it to a temp folder and launches it; see extractEmbeddedBackend() in
# ui/main.cpp. Without it the UI falls back to a sibling HealthTrackerAPI
# executable or to system Python.
option(HEALTHTRACKER_EMBED_BACKEND "Embed the Python API executable into HealthTracker" ON)

if(WIN32)
    set(HEALTHTRACKER_API_NAME "HealthTrackerAPI.exe")
else()
    set(HEALTHTRACKER_API_NAME "HealthTrackerAPI")
endif()
set(HEALTHTRACKER_EMBEDDED_API "${CMAKE_SOURCE_DIR}/embedded/${HEALTHTRACKER_API_NAME}")
set(HEALTHTRACKER_RESOURCE_FILES "")
if(HEALTHTRACKER_EMBED_BACKEND AND EXISTS "${HEALTHTRACKER_EMBEDDED_API}")
    configure_file(${CMAKE_SOURCE_DIR}/resources.qrc.in
        ${CMAKE_BINARY_DIR}/embedded_backend.qrc @ONLY)
    list(APPEND HEALTHTRACKER_RESOURCE_FILES ${CMAKE_BINARY_DIR}/embedded_backend.qrc)
    message(STATUS "Embedding Python API into HealthTracker: ${HEALTHTRACKER_EMBEDDED_API}")
else()
    message(STATUS "No embedded Python API found. Run 'python build_python_api.py' "
        "before configuring for a single-executable build.")
endif()

# App icon set (SVG icons + logo) compiled in as Qt resources.
set(HEALTHTRACKER_UI_RESOURCES ${CMAKE_SOURCE_DIR}/assets/healthtracker.qrc)

# Add the main executable
if(HEALTHTRACKER_WIN32)
    add_executable(HealthTracker WIN32 ui/main.cpp ${HEALTHTRACKER_UI_RESOURCES} ${HEALTHTRACKER_RESOURCE_FILES})
    # Windows taskbar / Explorer icon (IDI_ICON1).
    target_sources(HealthTracker PRIVATE ${CMAKE_SOURCE_DIR}/assets/healthtracker.rc)
else()
    add_executable(HealthTracker ui/main.cpp ${HEALTHTRACKER_UI_RESOURCES} ${HEALTHTRACKER_RESOURCE_FILES})
endif()

target_link_libraries(HealthTracker PRIVATE Qt6::Widgets Qt6::Network Qt6::Svg)

target_compile_definitions(HealthTracker PRIVATE
    HEALTH_SOURCE_DIR="${CMAKE_SOURCE_DIR}"
)

# Install targets for packaging
install(TARGETS HealthTracker
    RUNTIME DESTINATION bin
    BUNDLE DESTINATION .
)

# Copy Python backend for distribution
add_custom_target(copy_backend ALL
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_SOURCE_DIR}/backend
        ${CMAKE_BINARY_DIR}/backend
    COMMENT "Copying Python backend to build directory"
)

# Platform-specific deployment
if(WIN32)
    # Windows: use windeployqt
    find_program(WINDEPLOYQT windeployqt)
    if(WINDEPLOYQT)
        add_custom_command(TARGET HealthTracker POST_BUILD
            COMMAND ${WINDEPLOYQT} --release --no-translations $<TARGET_FILE:HealthTracker>
            WORKING_DIRECTORY $<TARGET_FILE_DIR:HealthTracker>
            COMMENT "Deploying Qt libraries with windeployqt"
        )
    endif()
elseif(APPLE)
    # macOS: create app bundle
    set_target_properties(HealthTracker PROPERTIES
        MACOSX_BUNDLE TRUE
        MACOSX_BUNDLE_INFO_PLIST ${CMAKE_SOURCE_DIR}/Info.plist
    )
    # macdeployqt for bundling Qt frameworks
    find_program(MACDEPLOYQT macdeployqt)
    if(MACDEPLOYQT)
        add_custom_command(TARGET HealthTracker POST_BUILD
            COMMAND ${MACDEPLOYQT} $<TARGET_FILE_DIR:HealthTracker>/HealthTracker.app
            COMMENT "Deploying Qt frameworks with macdeployqt"
        )
    endif()
else()
    # Linux: could use linuxdeployqt or create AppImage
    find_program(LINUXDEPLOYQT linuxdeployqt)
    if(LINUXDEPLOYQT)
        add_custom_command(TARGET HealthTracker POST_BUILD
            COMMAND ${LINUXDEPLOYQT} $<TARGET_FILE:HealthTracker> -appimage
            COMMENT "Creating AppImage with linuxdeployqt"
        )
    endif()
endif()