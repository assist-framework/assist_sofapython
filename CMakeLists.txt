cmake_minimum_required(VERSION 3.10)
project(assist_pylib_sofapython3)

macro(sofa_python_callback TARGET_NAME)
    set_property(TARGET ${TARGET_NAME} PROPERTY EXCLUDE_FROM_ALL FALSE)
    assist_mark_target_external(${TARGET_NAME})

    get_target_property(_type ${TARGET_NAME} TYPE)

    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang" AND NOT MSVC)
        if(_type STREQUAL "INTERFACE_LIBRARY")
            target_compile_options(${TARGET_NAME} INTERFACE
                -Wno-deprecated-declarations
                -Wno-extra-semi
            )
        else()
            target_compile_options(${TARGET_NAME} PRIVATE
                -w
                -Wno-deprecated-declarations
                -Wno-extra-semi
            )
        endif()
    endif()

    # MSVC's /GL objects cannot be read by CMake's Windows export scanner.
    # Also work around the GCC 13 IPA modref error in pybind11 bindings.
    # Source options appear after the inherited pybind11::lto options.
    if("${TARGET_NAME}" MATCHES "^Bindings\\." AND NOT _type STREQUAL "INTERFACE_LIBRARY")
        unset(_sp3_no_lto)
        if(MSVC)
            set(_sp3_no_lto /GL-)
        elseif(CMAKE_CXX_COMPILER_ID STREQUAL "GNU"
               AND CMAKE_CXX_COMPILER_VERSION VERSION_GREATER_EQUAL 13
               AND CMAKE_CXX_COMPILER_VERSION VERSION_LESS 14)
            set(_sp3_no_lto -fno-lto)
            target_link_options(${TARGET_NAME} PRIVATE -fno-lto)
        endif()
        if(DEFINED _sp3_no_lto)
            set_property(TARGET ${TARGET_NAME} PROPERTY INTERPROCEDURAL_OPTIMIZATION FALSE)
            get_target_property(_sp3_sources ${TARGET_NAME} SOURCES)
            foreach(_sp3_source IN LISTS _sp3_sources)
                if(_sp3_source MATCHES "\\.(cpp|cxx|cc|C)$")
                    set_property(SOURCE "${_sp3_source}"
                        TARGET_DIRECTORY ${TARGET_NAME}
                        APPEND PROPERTY COMPILE_OPTIONS "${_sp3_no_lto}")
                endif()
            endforeach()
        endif()
    endif()

    if(WIN32 AND "${TARGET_NAME}" STREQUAL "Bindings.SofaTypes")
        # This module is imported by Python and only needs its PyInit export.
        # Exporting all instantiated types exceeds the COFF import-library limit.
        set_property(TARGET "${TARGET_NAME}" PROPERTY WINDOWS_EXPORT_ALL_SYMBOLS FALSE)
    endif()

    if(TARGET copy_python3 AND "${TARGET_NAME}" MATCHES "^Bindings\\.")
        add_dependencies(copy_python3 "${TARGET_NAME}")
    endif()

    assist_target_link_library(${TARGET_NAME})

    if (EXISTS "${CMAKE_BINARY_DIR}/lib/cmake/${TARGET_NAME}Config.cmake")
        file(RENAME "${CMAKE_BINARY_DIR}/lib/cmake/${TARGET_NAME}Config.cmake" "${CMAKE_BINARY_DIR}/lib/assist/${TARGET_NAME}Config.cmake")
    endif()

    _export(TARGETS ${TARGET_NAME} FILE "${CMAKE_BINARY_DIR}/lib/assist/${TARGET_NAME}Targets.cmake")

    if ("${TARGET_NAME}" STREQUAL "Plugin")
        set_target_properties(${TARGET_NAME} PROPERTIES
            ARCHIVE_OUTPUT_DIRECTORY ${ASSIST_ARCHIVE_OUTPUT_DIRECTORY}
            LIBRARY_OUTPUT_DIRECTORY ${ASSIST_INSTALL_LIBS}
            RUNTIME_OUTPUT_DIRECTORY ${CMAKE_INSTALL_BIN})
    endif()

endmacro()

macro(add_sofa_python)
    assist_get_global_property(ASSIST_ACTIVATION_CALLBACK)
    set(OLD_CALLBACK "${ASSIST_ACTIVATION_CALLBACK}")
    assist_set_global_property(ASSIST_ACTIVATION_CALLBACK "sofa_python_callback")
    add_assist_exlib(sofapython3)
    assist_set_global_property(ASSIST_ACTIVATION_CALLBACK "${OLD_CALLBACK}")
endmacro()

#Add real sofapython 3 module (change callback to let libraries where they should in the lib directoory)
add_sofa_python()

set(CMAKE_CXX_STANDARD 17)
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang" AND NOT MSVC)
    add_compile_options(-Wno-deprecated -Wno-deprecated-declarations)
endif()


include_directories(src/)

file(GLOB_RECURSE HEADER_FILES
    "src/*.h"
    "src/*.inl"
)

file(GLOB_RECURSE SOURCE_FILES
    "src/*.cpp"
)

find_package(assist_pylib REQUIRED )
find_package(assist_sofa REQUIRED)

find_package(SofaPython3::Plugin REQUIRED)

add_library(${PROJECT_NAME} SHARED ${SOURCE_FILES} ${HEADER_FILES})
target_link_libraries(${PROJECT_NAME}
    assist_pylib
    assist_sofa
    SofaPython3::Plugin
)

assist_create_plugin(${PROJECT_NAME}
    persistence [[silent]]
)

##Copy Sofapython dir to install
add_custom_target(copy_python3 ALL
    COMMAND "${CMAKE_COMMAND}"
        "-DSOURCE_DIRECTORY=${CMAKE_BINARY_DIR}/lib/python3"
        "-DRUNTIME_DIRECTORY=${ASSIST_INSTALL_LIBS}/python3"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/copy_python_runtime.cmake"
    VERBATIM
)

# The runtime package contains Python extension modules, not just .py files.
# A targeted Assist plugin build must compile them before copying the package;
# otherwise PyFile imports SofaRuntime or Sofa.Helper from an incomplete tree.
foreach(_sofa_python_binding IN ITEMS
        Bindings.SofaRuntime Bindings.Sofa.Helper Bindings.Sofa.Core
        Bindings.Sofa.Simulation Bindings.Sofa.Types Bindings.SofaTypes)
    if(TARGET ${_sofa_python_binding})
        add_dependencies(copy_python3 ${_sofa_python_binding})
    endif()
endforeach()

# Scene-loading builds often request only the Assist plugin target, not ALL.
# Its embedded interpreter needs the Python bindings in the runtime tree before
# a PyFile can import Sofa or SofaRuntime.
add_dependencies(${PROJECT_NAME} copy_python3)
