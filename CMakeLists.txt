cmake_minimum_required(VERSION 3.16)

project(NexRoom VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Ensure MSVC treats sources as UTF-8 to support non-ASCII literals/comments
if(MSVC)
    add_compile_options(/utf-8)
endif()

# Find required Qt5 components
find_package(Qt5 5.15.2 REQUIRED COMPONENTS
    Core
    Widgets
    Gui
    Multimedia
    MultimediaWidgets
    Network
    WebSockets
    Concurrent
)

# Set Qt5 properties
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

# Include directories
include_directories(${CMAKE_SOURCE_DIR}/src)
include_directories(${CMAKE_SOURCE_DIR}/src/ui)
include_directories(${CMAKE_SOURCE_DIR}/src/core)
include_directories(${CMAKE_SOURCE_DIR}/src/network)
include_directories(${CMAKE_SOURCE_DIR}/src/media)
include_directories(${CMAKE_SOURCE_DIR}/src/utils)

# Source files
set(SOURCES
    src/main.cpp
    src/ui/MainWindow.cpp
    src/ui/MeetingWidget.cpp
    src/ui/ChatWidget.cpp
    src/ui/MeetingWindow.cpp
    src/ui/JoinMeetingDialog.cpp
    src/ui/CreateMeetingDialog.cpp
    src/ui/InviteDialog.cpp
    src/ui/SettingsDialog.cpp
    src/ui/BeautyPreviewDialog.cpp
    src/core/MeetingManager.cpp
    src/media/AudioVideoEngine.cpp
    src/media/NativePeerConnectionManager.cpp
    src/media/RecordingManager.cpp
    src/network/NetworkManager.cpp
    src/utils/ThemeManager.cpp
)

# Header files
set(HEADERS
    src/ui/MainWindow.h
    src/ui/MeetingWidget.h
    src/ui/ChatWidget.h
    src/ui/MeetingWindow.h
    src/ui/JoinMeetingDialog.h
    src/ui/CreateMeetingDialog.h
    src/ui/InviteDialog.h
    src/ui/SettingsDialog.h
    src/ui/BeautyPreviewDialog.h
    src/core/MeetingManager.h
    src/media/AudioVideoEngine.h
    src/media/PeerConnectionManager.h
    src/media/NativePeerConnectionManager.h
    src/media/RecordingManager.h
    src/network/NetworkManager.h
    src/utils/ThemeManager.h
)

# UI files
set(UI_FILES
    # Add .ui files here when needed
)

# Resource files
set(RESOURCES
    resources/resources.qrc
)

# Create executable
add_executable(NexRoom
    ${SOURCES}
    ${HEADERS}
    ${UI_FILES}
    ${RESOURCES}
)

# Feature toggle: native libwebrtc integration (off by default)
option(ENABLE_NATIVE_WEBRTC "Enable native libwebrtc integration" OFF)
if(ENABLE_NATIVE_WEBRTC)
    # Define native webrtc compile switch for source code
    target_compile_definitions(NexRoom PRIVATE NATIVE_WEBRTC_ENABLED)

    # Allow passing paths via -DWEBRTC_INCLUDE_DIR / -DWEBRTC_LIB_DIR,
    # or fall back to environment variables if provided.
    if(NOT WEBRTC_INCLUDE_DIR AND DEFINED ENV{WEBRTC_INCLUDE_DIR})
        set(WEBRTC_INCLUDE_DIR $ENV{WEBRTC_INCLUDE_DIR})
    endif()
    if(NOT WEBRTC_LIB_DIR AND DEFINED ENV{WEBRTC_LIB_DIR})
        set(WEBRTC_LIB_DIR $ENV{WEBRTC_LIB_DIR})
    endif()

    set(WEBRTC_INCLUDE_DIR ${WEBRTC_INCLUDE_DIR} CACHE PATH "Path to libwebrtc include")
    set(WEBRTC_LIB_DIR ${WEBRTC_LIB_DIR} CACHE PATH "Path to libwebrtc libs")

    if(NOT WEBRTC_INCLUDE_DIR OR NOT WEBRTC_LIB_DIR)
        message(FATAL_ERROR "ENABLE_NATIVE_WEBRTC requires WEBRTC_INCLUDE_DIR and WEBRTC_LIB_DIR.\n"
                           "Set them via -DWEBRTC_INCLUDE_DIR=... -DWEBRTC_LIB_DIR=... or environment variables.")
    endif()

    message(STATUS "Using libwebrtc include: ${WEBRTC_INCLUDE_DIR}")
    message(STATUS "Using libwebrtc libs: ${WEBRTC_LIB_DIR}")

    # Include primary headers and abseil headers as recommended by vendor package
    include_directories(${WEBRTC_INCLUDE_DIR})
    if(EXISTS "${WEBRTC_INCLUDE_DIR}/third_party/abseil-cpp")
        include_directories("${WEBRTC_INCLUDE_DIR}/third_party/abseil-cpp")
    endif()

    # Link the main webrtc library (MSVC: static .lib)
    if(EXISTS "${WEBRTC_LIB_DIR}/webrtc.lib")
        target_link_libraries(NexRoom "${WEBRTC_LIB_DIR}/webrtc.lib")
    else()
        message(FATAL_ERROR "webrtc.lib not found in ${WEBRTC_LIB_DIR}")
    endif()

    # Windows/MSVC recommended compile definitions and C++ standard requirements
    if(MSVC)
        target_compile_definitions(NexRoom PRIVATE WEBRTC_WIN NOMINMAX RTC_ENABLE_WIN_WGC
            $<$<CONFIG:Debug>:_ITERATOR_DEBUG_LEVEL=0>)
        # libwebrtc 5735 headers use designated initializers that require C++20 in MSVC.
        # Explicitly force MSVC to use C++20 for this target.
        set(CMAKE_CXX_STANDARD 20)
        set(CMAKE_CXX_STANDARD_REQUIRED ON)
        target_compile_options(NexRoom PRIVATE /std:c++20)

        # Link required Windows system libraries referenced by libwebrtc
        # - iphlpapi: GetAdaptersAddresses
        # - winmm: timeBeginPeriod/timeEndPeriod/timeSetEvent/timeKillEvent/timeGetTime
        # - secur32: SSPI (InitializeSecurityContextA, AcquireCredentialsHandleA, etc.)
        # - msdmo: DMO helpers (MoInitMediaType/MoFreeMediaType)
        # - wmcodecdspuuid: CLSID_CWMAudioAEC
        # - strmiids: IID_IMediaBuffer
        target_link_libraries(NexRoom iphlpapi winmm secur32 msdmo dmoguids wmcodecdspuuid strmiids)

        # Match prebuilt libwebrtc runtime: force static CRT (/MT) for all configs.
        # Many libwebrtc prebuilt packages ship only a Release-static (/MT) webrtc.lib.
        # Using /MTd in Debug causes LNK2038 RuntimeLibrary mismatch against webrtc.lib.
        # We therefore standardize on /MT for Debug and Release when native WebRTC is enabled.
        set_property(TARGET NexRoom PROPERTY MSVC_RUNTIME_LIBRARY "MultiThreaded")
    endif()

    # Build the isolated native implementation CU with stricter, Qt-macro-free settings
    target_sources(NexRoom PRIVATE src/media/webrtc_native_impl.cpp)
    set_source_files_properties(src/media/webrtc_native_impl.cpp PROPERTIES
        COMPILE_DEFINITIONS "QT_NO_SIGNALS_SLOTS_KEYWORDS;NOMINMAX;WIN32_LEAN_AND_MEAN"
    )
    if(MSVC)
        set_source_files_properties(src/media/webrtc_native_impl.cpp PROPERTIES
            COMPILE_OPTIONS "/permissive-;/Zc:preprocessor"
        )
    endif()
endif()

# Link Qt5 libraries
target_link_libraries(NexRoom
    Qt5::Core
    Qt5::Widgets
    Qt5::Gui
    Qt5::Network
    Qt5::Multimedia
    Qt5::MultimediaWidgets
    Qt5::WebSockets
    Qt5::Concurrent
)

# Platform-specific configurations
if(WIN32)
    # Windows specific settings
    set_target_properties(NexRoom PROPERTIES
        WIN32_EXECUTABLE TRUE
    )
    # For Debug configuration under MSVC, link as Console subsystem to show a console
    # window for runtime logs when debugging.
    if(MSVC)
        target_link_options(NexRoom PRIVATE $<$<CONFIG:Debug>:/SUBSYSTEM:CONSOLE>)
    endif()
    
    # Add Windows libraries for system integration
    target_link_libraries(NexRoom
        user32
        shell32
        ole32
    )

    # Unify runtime output to a shared run directory (toolchain-separated)
    # This avoids environment differences when launching the app.
    set(RUNTIME_BASE_DIR "${CMAKE_SOURCE_DIR}/run")
    if(MSVC)
        set_target_properties(NexRoom PROPERTIES
            RUNTIME_OUTPUT_DIRECTORY_DEBUG "${RUNTIME_BASE_DIR}/msvc/Debug"
            RUNTIME_OUTPUT_DIRECTORY_RELEASE "${RUNTIME_BASE_DIR}/msvc/Release"
            RUNTIME_OUTPUT_DIRECTORY_RELWITHDEBINFO "${RUNTIME_BASE_DIR}/msvc/RelWithDebInfo"
            RUNTIME_OUTPUT_DIRECTORY_MINSIZEREL "${RUNTIME_BASE_DIR}/msvc/MinSizeRel"
        )
    else()
        # Single-config generators (e.g., MinGW Makefiles)
        set_target_properties(NexRoom PROPERTIES
            RUNTIME_OUTPUT_DIRECTORY "${RUNTIME_BASE_DIR}/mingw"
        )
    endif()
endif()

if(APPLE)
    # macOS specific settings
    set_target_properties(NexRoom PROPERTIES
        MACOSX_BUNDLE TRUE
        MACOSX_BUNDLE_INFO_PLIST ${CMAKE_SOURCE_DIR}/Info.plist
    )

    # Deploy Qt frameworks and plugins into the .app bundle
    find_program(MACDEPLOYQT_EXECUTABLE macdeployqt HINTS ${Qt5_DIR}/../../../bin /usr/local/opt/qt5/bin /usr/local/opt/qt/bin /opt/homebrew/opt/qt@5/bin /opt/homebrew/opt/qt/bin)
    if(MACDEPLOYQT_EXECUTABLE)
        add_custom_command(TARGET NexRoom POST_BUILD
            COMMAND ${MACDEPLOYQT_EXECUTABLE} $<TARGET_BUNDLE_DIR:NexRoom> -verbose=2
            COMMENT "Deploying Qt frameworks/plugins into NexRoom.app"
        )
    else()
        message(WARNING "macdeployqt not found. Please ensure Qt5 is installed and available in PATH for macOS deployment.")
    endif()
endif()

# Install configuration
install(TARGETS NexRoom
    BUNDLE DESTINATION .
    RUNTIME DESTINATION bin
)

# Copy Qt5 dependencies (for deployment)
if(WIN32)
    find_program(WINDEPLOYQT_EXECUTABLE windeployqt HINTS ${Qt5_DIR}/../../../bin)
    if(WINDEPLOYQT_EXECUTABLE)
        add_custom_command(TARGET NexRoom POST_BUILD
            COMMAND ${WINDEPLOYQT_EXECUTABLE} $<TARGET_FILE:NexRoom>
            COMMENT "Deploying Qt libraries"
        )
    endif()
endif()