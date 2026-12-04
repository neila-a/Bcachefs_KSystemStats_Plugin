cmake_minimum_required(VERSION 4.5.0)

project(bcachefs_ksystemstats_plugin
    LANGUAGES C CXX
    VERSION 0.1.0
    SPDX_LICENSE GPL-3.0-or-later
    DESCRIPTION "A plugin for KSystemStats that adds sensors which can not only read information about an entire Bcachefs volume, but also read information about each individual device."
    HOMEPAGE_URL https://github.com/neila-a/Bcachefs_KSystemStats_Plugin
)

# 让 kcoreaddons_add_plugin 生成可加载的共享模块插件（默认 OFF 会编成静态库且不安装）。
set(BUILD_SHARED_LIBS ON)

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

set(CMAKE_C_STANDARD 23)
set(CMAKE_C_STANDARD_REQUIRED ON)

set(CMAKE_CXX_STANDARD 26)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(BCACHEFS_TOOLS_DIR "" CACHE PATH "bcachefs-tools src")
if(NOT BCACHEFS_TOOLS_DIR AND DEFINED ENV{BCACHEFS_TOOLS_DIR})
    set(BCACHEFS_TOOLS_DIR "$ENV{BCACHEFS_TOOLS_DIR}" CACHE PATH "bcachefs-tools src" FORCE)
endif()
# 本插件不使用 C++ 模块；关闭 GCC 16 的模块依赖扫描，避免含非 ASCII 路径的 #include 在扫描阶段失败。
set(CMAKE_CXX_SCAN_FOR_MODULES OFF)

find_package(Qt6 REQUIRED COMPONENTS Core)
qt_standard_project_setup(REQUIRES 6.10)
find_package(KF6CoreAddons REQUIRED)
find_package(KSysGuard REQUIRED)

# kcoreaddons_add_plugin 需要 CMAKE_LIBRARY_OUTPUT_DIRECTORY（通常由
# KDECMakeSettings 设置），此处显式指定以满足宏的要求。
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)

add_subdirectory(src)
