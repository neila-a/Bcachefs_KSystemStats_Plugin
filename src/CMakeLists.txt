if(NOT BCACHEFS_TOOLS_DIR)
    message(FATAL_ERROR "BCACHEFS_TOOLS_DIR must be set")
endif()

kcoreaddons_add_plugin(bcachefs_ksystemstats_plugin
    SOURCES
        bcachefs_ksystemstats_plugin.cpp
        bcachefs_ioctl_bridge.c
    INSTALL_NAMESPACE ksystemstats
)
target_sources(bcachefs_ksystemstats_plugin PRIVATE FILE_SET CXX_MODULES FILES
    usagetype.cpp
    fsusage.cpp
    deviceusage.cpp
    mounttable.cpp
    scopedfd.cpp
    bufferresult.cpp
    volumesensorobject.cpp
    devicesensorobject.cpp
    bcachefssensorcontainer.cpp
    sensorobjectwithhelpers.cpp
)
target_compile_definitions(bcachefs_ksystemstats_plugin PRIVATE
    TRANSLATION_DOMAIN="${PROJECT_NAME}"
)
# bcachefs ioctl 头文件只由 C 桥接层需要；若加到 C++ 目标上，
# fs/debug/debug.h 会劫持 STL 的 <debug/debug.h>。
target_compile_options(bcachefs_ksystemstats_plugin PRIVATE
    $<$<COMPILE_LANGUAGE:C>:-I${BCACHEFS_TOOLS_DIR}/fs>
    $<$<COMPILE_LANGUAGE:C>:-I${BCACHEFS_TOOLS_DIR}/include>
)
target_link_libraries(bcachefs_ksystemstats_plugin
    PRIVATE
        Qt6::Core
        KF6::CoreAddons
        KF6::I18n
        KSysGuard::SystemStats
)
