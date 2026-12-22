cmake_minimum_required(VERSION 3.20)
project(FileBridge VERSION 1.1.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt5 5.12 REQUIRED COMPONENTS Core Gui Widgets Network)

# libssh2 静态库安装目录（WinCNG 后端，无第三方 DLL 依赖）
set(LIBSSH2_ROOT "C:/libs/libssh2-install" CACHE PATH "libssh2 安装目录")

if(NOT EXISTS "${LIBSSH2_ROOT}/lib/libssh2.lib")
    message(FATAL_ERROR "未找到 libssh2 静态库: ${LIBSSH2_ROOT}/lib/libssh2.lib")
endif()

add_executable(FileBridge WIN32
    src/main.cpp
    src/mainwindow.cpp
    src/connectdialog.cpp
    src/sshworker.cpp
    src/sftpsession.cpp
    src/theme.cpp
    src/i18n.cpp
    src/entrytablemodel.cpp
    src/fileview.cpp
    res/resources.qrc
    res/app.rc
)

target_include_directories(FileBridge PRIVATE src "${LIBSSH2_ROOT}/include")
target_link_libraries(FileBridge PRIVATE
    Qt5::Widgets
    Qt5::Network
    "${LIBSSH2_ROOT}/lib/libssh2.lib"
    ws2_32
    crypt32
    dwmapi
)
target_compile_options(FileBridge PRIVATE /utf-8)