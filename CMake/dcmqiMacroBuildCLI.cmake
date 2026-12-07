#-----------------------------------------------------------------------------
# dcmqiMacroBuildCLI(NAME <name> [TARGET_LIBRARIES <library>...] [EXECUTABLE_ONLY])
#
# Builds the dcmqi command-line application <name> from <name>.cxx and
# <name>.xml in the current source directory:
#
#  - <name>CLP.h is generated from <name>.xml by dcmqiGenerateCLP
#    (apps/GenerateCLP). It defines the PARSE_ARGS macro that <name>.cxx calls.
#  - <name>Lib is a static library with the application code. Its main() is
#    renamed ModuleEntryPoint so that test drivers can link it.
#  - <name> is the executable, built from dcmqiCLIExecutableWrapper.cxx.
#    <name>.xml is copied next to it and installed with it.
#  - With MSVC, the C/C++ runtime DLLs are installed next to the executables
#    (InstallRequiredSystemLibraries; CMAKE_INSTALL_SYSTEM_RUNTIME_LIBS_SKIP
#    turns this off).
#
# Applications are always built as executables; EXECUTABLE_ONLY is accepted
# for compatibility and has no effect.
#
# Sets <name>_TARGETS_FOLDER in the calling scope.
#
# Requires DCMQI_TCLAP_INCLUDE_DIR (set in the top-level CMakeLists.txt) and
# the dcmqiGenerateCLP target.
#

function(dcmqiMacroBuildCLI)
  cmake_parse_arguments(_CLI "EXECUTABLE_ONLY" "NAME" "TARGET_LIBRARIES" ${ARGN})
  if(_CLI_UNPARSED_ARGUMENTS)
    message(FATAL_ERROR "dcmqiMacroBuildCLI: unknown arguments: ${_CLI_UNPARSED_ARGUMENTS}")
  endif()
  if(NOT _CLI_NAME)
    message(FATAL_ERROR "dcmqiMacroBuildCLI: NAME is required")
  endif()
  if(NOT TARGET dcmqiGenerateCLP)
    message(FATAL_ERROR "dcmqiMacroBuildCLI: the dcmqiGenerateCLP target is not defined")
  endif()
  if(NOT DCMQI_TCLAP_INCLUDE_DIR)
    message(FATAL_ERROR "dcmqiMacroBuildCLI: DCMQI_TCLAP_INCLUDE_DIR is not set")
  endif()

  set(name ${_CLI_NAME})
  set(xml ${CMAKE_CURRENT_SOURCE_DIR}/${name}.xml)
  set(source ${CMAKE_CURRENT_SOURCE_DIR}/${name}.cxx)
  set(header ${CMAKE_CURRENT_BINARY_DIR}/${name}CLP.h)
  foreach(file IN ITEMS ${xml} ${source})
    if(NOT EXISTS ${file})
      message(FATAL_ERROR "dcmqiMacroBuildCLI: ${file} does not exist")
    endif()
  endforeach()

  set(folder Module-${name})

  # <name>CLP.h
  add_custom_command(
    OUTPUT ${header}
    COMMAND dcmqiGenerateCLP ${xml} ${header}
    DEPENDS ${xml} dcmqiGenerateCLP
    COMMENT "Generating ${name}CLP.h"
    VERBATIM
    )

  # <name>Lib
  add_library(${name}Lib STATIC ${source} ${header})
  target_compile_definitions(${name}Lib PRIVATE main=ModuleEntryPoint)
  # The TCLAP headers go first, ahead of any other copy of TCLAP on the
  # include path, such as one installed next to the headers of a dependency.
  target_include_directories(${name}Lib BEFORE PUBLIC
    ${DCMQI_TCLAP_INCLUDE_DIR}
    ${DCMQI_SOURCE_DIR}/apps/GenerateCLP
    ${CMAKE_CURRENT_BINARY_DIR}
    )
  target_link_libraries(${name}Lib PUBLIC ${_CLI_TARGET_LIBRARIES})
  set_target_properties(${name}Lib PROPERTIES FOLDER "${folder}")

  # <name>
  add_executable(${name} ${DCMQI_SOURCE_DIR}/CMake/dcmqiCLIExecutableWrapper.cxx)
  target_link_libraries(${name} PRIVATE ${name}Lib)
  set_target_properties(${name} PROPERTIES FOLDER "${folder}")
  if(APPLE)
    set_property(TARGET ${name} APPEND_STRING PROPERTY LINK_FLAGS " -Wl,-rpath,@loader_path/../../../")
  endif()

  # The XML descriptor goes next to the executable.
  add_custom_command(TARGET ${name} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different ${xml} $<TARGET_FILE_DIR:${name}>
    VERBATIM
    )

  install(TARGETS ${name}
    RUNTIME DESTINATION ${DCMQI_INSTALL_BIN_DIR} COMPONENT RuntimeLibraries
    )
  install(FILES ${xml}
    DESTINATION ${DCMQI_INSTALL_BIN_DIR} COMPONENT RuntimeLibraries
    )

  # The Microsoft C/C++ runtime DLLs are installed next to the executables,
  # once, so that the applications run on systems without the Visual C++
  # Redistributable.
  get_property(runtime_installed GLOBAL PROPERTY DCMQI_CLI_SYSTEM_RUNTIME_INSTALLED)
  if(MSVC AND NOT runtime_installed)
    set_property(GLOBAL PROPERTY DCMQI_CLI_SYSTEM_RUNTIME_INSTALLED TRUE)
    set(CMAKE_INSTALL_SYSTEM_RUNTIME_DESTINATION ${DCMQI_INSTALL_BIN_DIR})
    set(CMAKE_INSTALL_SYSTEM_RUNTIME_COMPONENT RuntimeLibraries)
    include(InstallRequiredSystemLibraries)
  endif()

  set(${name}_TARGETS_FOLDER ${folder} PARENT_SCOPE)
endfunction()
