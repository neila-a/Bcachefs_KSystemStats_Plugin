find_program(GETTEXT_MSGFMT_EXECUTABLE msgfmt)

if(NOT GETTEXT_MSGFMT_EXECUTABLE)
    message(STATUS "msgfmt not found. Translations will *not* be installed")
    return()
endif()

set(catalogname ${PROJECT_NAME})

file(GLOB PO_FILES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/*.po)
set(GMO_FILES)

foreach(_poFile IN LISTS PO_FILES)
    get_filename_component(_poFileName ${_poFile} NAME)
    string(REGEX REPLACE "^${catalogname}_?" "" _langCode ${_poFileName})
    string(REGEX REPLACE "\\.po$" "" _langCode ${_langCode})

    if(_langCode)
        get_filename_component(_lang ${_poFile} NAME_WE)
        set(_gmoFile ${CMAKE_CURRENT_BINARY_DIR}/${_lang}.gmo)

        add_custom_command(OUTPUT ${_gmoFile}
            COMMAND ${GETTEXT_MSGFMT_EXECUTABLE} --check -o ${_gmoFile} ${_poFile}
            DEPENDS ${_poFile}
            COMMENT "Compiling ${_langCode} translations"
        )
        install(FILES ${_gmoFile}
            DESTINATION share/locale/${_langCode}/LC_MESSAGES
            RENAME ${catalogname}.mo
        )
        list(APPEND GMO_FILES ${_gmoFile})
    endif()
endforeach()

add_custom_target(translations ALL DEPENDS ${GMO_FILES})
