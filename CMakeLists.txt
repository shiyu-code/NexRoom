cmake_minimum_required(VERSION 3.16)

project(NexRoom VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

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
    src/ui/JoinMeetingDialog.cpp
    src/ui/InviteDialog.cpp
    src/ui/SettingsDialog.cpp
    src/core/MeetingManager.cpp
    src/media/AudioVideoEngine.cpp
    src/media/RecordingManager.cpp
    src/network/NetworkManager.cpp
    src/utils/ThemeManager.cpp
)

# Header files
set(HEADERS
    src/ui/MainWindow.h
    src/ui/MeetingWidget.h
    src/ui/ChatWidget.h
    src/ui/JoinMeetingDialog.h
    src/ui/InviteDialog.h
    src/ui/SettingsDialog.h
    src/core/MeetingManager.h
    src/media/AudioVideoEngine.h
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
    
    # Add Windows libraries for system integration
    target_link_libraries(NexRoom
        user32
        shell32
        ole32
    )
endif()

if(APPLE)
    # macOS specific settings
    set_target_properties(NexRoom PROPERTIES
        MACOSX_BUNDLE TRUE
        MACOSX_BUNDLE_INFO_PLIST ${CMAKE_SOURCE_DIR}/Info.plist
    )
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