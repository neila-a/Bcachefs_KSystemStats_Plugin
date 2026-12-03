kcoreaddons_add_plugin(bcachefs_ksystemstats_plugin
    SOURCES
        bcachefs_ksystemstats_plugin.cpp
    INSTALL_NAMESPACE ksystemstats
)
target_link_libraries(bcachefs_ksystemstats_plugin 
    PRIVATE 
        Qt6::Core 
        KF6::CoreAddons
)

if(NOT BCACHEFS_TOOLS_DIR)
    message(FATAL_ERROR "BCACHEFS_TOOLS_DIR must be set")
endif()

add_executable(bkp_test
    test.cpp
    bcachefs_ioctl_bridge.c
)
target_include_directories(bkp_test
    PRIVATE
        ${BCACHEFS_TOOLS_DIR}/include
)
# 该路径仅用于 C 文件；若加到 C++ 目标上，fs/debug/debug.h 会劫持 STL 的 <debug/debug.h>。
target_compile_options(bkp_test PRIVATE
    $<$<COMPILE_LANGUAGE:C>:-I${BCACHEFS_TOOLS_DIR}/fs>
)
target_link_libraries(bkp_test
    PRIVATE 
        Qt6::Core 
        KF6::CoreAddons
)
install(TARGETS bkp_test)
