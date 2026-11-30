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
