cmake_minimum_required(VERSION 3.16)

project(YukiConvert VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

# Build for smallest size
set(CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE} -Os -s")
set(CMAKE_BUILD_TYPE Release)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets)

# Optional components
find_package(Qt6 COMPONENTS Multimedia Pdf QUIET)

if(TARGET Qt6::Multimedia)
    set(HAVE_QT_MULTIMEDIA ON)
    message(STATUS "Qt6 Multimedia found")
else()
    set(HAVE_QT_MULTIMEDIA OFF)
    message(WARNING "Qt6 Multimedia not found - some features will be disabled")
endif()

if(TARGET Qt6::Pdf)
    set(HAVE_QT_PDF ON)
    message(STATUS "Qt6 Pdf found")
else()
    set(HAVE_QT_PDF OFF)
    message(WARNING "Qt6 Pdf not found - PDF preview will be disabled")
endif()

set(PROJECT_SOURCES
    src/main.cpp
    src/mainwindow.cpp
    src/mainwindow.h
    src/imageconverter.cpp
    src/imageconverter.h
    src/ffmpegconverter.cpp
    src/ffmpegconverter.h
    src/documentconverter.cpp
    src/documentconverter.h
    src/conversionqueue.cpp
    src/conversionqueue.h
    src/taskselection.cpp
    src/taskselection.h
    src/filequeue.cpp
    src/filequeue.h
)

set(PROJECT_RESOURCES
    resources/resources.qrc
)

# Windows app icon
if(WIN32)
    set(APP_ICON_RESOURCE_WINDOWS "${CMAKE_CURRENT_SOURCE_DIR}/resources/app.rc")
    configure_file("${CMAKE_CURRENT_SOURCE_DIR}/resources/app.rc.in" "${APP_ICON_RESOURCE_WINDOWS}")
endif()

add_executable(YukiConvert
    ${PROJECT_SOURCES}
    ${PROJECT_RESOURCES}
    ${APP_ICON_RESOURCE_WINDOWS}
)

target_link_libraries(YukiConvert PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
)

if(HAVE_QT_MULTIMEDIA)
    target_link_libraries(YukiConvert PRIVATE Qt6::Multimedia)
endif()

if(HAVE_QT_PDF)
    target_link_libraries(YukiConvert PRIVATE Qt6::Pdf)
endif()

# Optimize for size and set Windows GUI subsystem
if(MINGW)
    target_link_options(YukiConvert PRIVATE
        -Wl,--gc-sections
        -Wl,--strip-all
        -mwindows
    )
    target_compile_options(YukiConvert PRIVATE -ffunction-sections -fdata-sections)
endif()
