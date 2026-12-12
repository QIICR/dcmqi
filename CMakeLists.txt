cmake_minimum_required(VERSION 3.20.6...3.22.6 FATAL_ERROR)

if("${CMAKE_VERSION}" VERSION_EQUAL "3.21.0")
  message(FATAL_ERROR "CMake version is ${CMAKE_VERSION} and using CMake==3.21.0 is not supported.\nSee https://gitlab.kitware.com/cmake/cmake/-/issues/22476")
endif()

if("${CMAKE_VERSION}" VERSION_GREATER_EQUAL "3.25.0" AND "${CMAKE_VERSION}" VERSION_LESS_EQUAL "3.25.2")
  message(FATAL_ERROR "CMake version is ${CMAKE_VERSION} and using CMake >=3.25.0,<=3.25.2 is not supported.\nSee https://gitlab.kitware.com/cmake/cmake/-/issues/24567")
endif()

#-----------------------------------------------------------------------------
# C++ standard
#
set(_msg "Setting C++ standard")
message(STATUS "${_msg}")
if(NOT DEFINED CMAKE_CXX_STANDARD)
  set(CMAKE_CXX_STANDARD 17)
endif()
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
message(STATUS "${_msg} - C++${CMAKE_CXX_STANDARD}")

set(CMAKE_POSITION_INDEPENDENT_CODE 1)

set(DCMQI_CMAKE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/CMake")

#-----------------------------------------------------------------------------
# Superbuild
#
set(CMAKE_MODULE_PATH "${DCMQI_CMAKE_DIR}" ${CMAKE_MODULE_PATH})
set(SUPERBUILD_TOPLEVEL_PROJECT DCMQI)
set(EXTERNAL_PROJECT_DIR ${CMAKE_CURRENT_SOURCE_DIR}/CMakeExternals)
set(EXTERNAL_PROJECT_FILE_PREFIX "")
include(ExternalProject)
include(ExternalProjectDependency)

#-----------------------------------------------------------------------------
if(APPLE)
  # Note: By setting CMAKE_OSX_* variables before any enable_language() or project() calls,
  #       we ensure that the bitness will be properly detected.
  include(dcmqiBlockSetCMakeOSXVariables)
  mark_as_superbuild(
    VARS CMAKE_OSX_ARCHITECTURES:STRING CMAKE_OSX_SYSROOT:PATH CMAKE_OSX_DEPLOYMENT_TARGET:STRING
    ALL_PROJECTS
    )
endif()

project(DCMQI)
string(TOLOWER ${PROJECT_NAME} PROJECT_NAME_LC)

#-----------------------------------------------------------------------------
# dcmqi is built on its own only. 3D Slicer runs the dcmqi applications as
# separate programs; current Slicer versions take them from the dcmqi Python
# package.
#
if(Slicer_DIR OR Slicer_SOURCE_DIR OR DCMQI_BUILD_SLICER_EXTENSION)
  message(FATAL_ERROR
    "dcmqi cannot be built as a 3D Slicer extension or as part of a 3D Slicer build "
    "(Slicer_DIR, Slicer_SOURCE_DIR or DCMQI_BUILD_SLICER_EXTENSION is set). "
    "Build dcmqi on its own instead.")
endif()

#-----------------------------------------------------------------------------
# Testing
#
include(CTest)
mark_as_superbuild(BUILD_TESTING)

set(TEMP_DIR ${CMAKE_BINARY_DIR}/Testing/Temporary)
mark_as_superbuild(TEMP_DIR:PATH)

#-----------------------------------------------------------------------------
# Set a default build type if none was specified
#
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  message(STATUS "Setting build type to 'Debug' as none was specified.")
  set(CMAKE_BUILD_TYPE Debug CACHE STRING "Choose the type of build." FORCE)
  mark_as_advanced(CMAKE_BUILD_TYPE)
  # Set the possible values of build type for cmake-gui
  set_property(CACHE CMAKE_BUILD_TYPE PROPERTY STRINGS "Debug" "Release"
    "MinSizeRel" "RelWithDebInfo")
endif()
if(NOT CMAKE_CONFIGURATION_TYPES)
  message(STATUS "Configuring with build type '${CMAKE_BUILD_TYPE}'")
  mark_as_superbuild(VARS CMAKE_BUILD_TYPE ALL_PROJECTS)
endif()

mark_as_superbuild(
  VARS
    CMAKE_PREFIX_PATH:STRING
    CMAKE_DEBUG_POSTFIX:STRING
  ALL_PROJECTS
  )

#-----------------------------------------------------------------------------
# Options

include(CMakeDependentOption)

option(DCMQI_BUILD_APPS "Build ${PROJECT_NAME} applications." ON)
mark_as_superbuild(DCMQI_BUILD_APPS)

option(DCMQI_BUILD_DOC "Build ${PROJECT_NAME} documentation." ON)
mark_as_superbuild(DCMQI_BUILD_DOC)

#-----------------------------------------------------------------------------
# Superbuild Option - Enabled by default
#
option(DCMQI_SUPERBUILD "Build ${PROJECT_NAME} and the projects it depends on." ON)
mark_as_advanced(DCMQI_SUPERBUILD)

#-----------------------------------------------------------------------------
# Output directories.
#
foreach(type LIBRARY RUNTIME ARCHIVE)
  # Make sure the directory exists
  if(DEFINED DCMQI_CMAKE_${type}_OUTPUT_DIRECTORY
     AND NOT EXISTS ${DCMQI_CMAKE_${type}_OUTPUT_DIRECTORY})
    message(FATAL_ERROR "DCMQI_CMAKE_${type}_OUTPUT_DIRECTORY is set to a non-existing directory [${DCMQI_CMAKE_${type}_OUTPUT_DIRECTORY}]")
  endif()

  if(DCMQI_SUPERBUILD)
    set(output_dir ${DCMQI_BINARY_DIR}/bin)
    if(NOT DEFINED DCMQI_CMAKE_${type}_OUTPUT_DIRECTORY)
      set(DCMQI_CMAKE_${type}_OUTPUT_DIRECTORY ${DCMQI_BINARY_DIR}/${PROJECT_NAME_LC}-build/bin)
    endif()
    mark_as_superbuild(DCMQI_CMAKE_${type}_OUTPUT_DIRECTORY:PATH)
  else()
    if(NOT DEFINED DCMQI_CMAKE_${type}_OUTPUT_DIRECTORY)
      set(output_dir ${DCMQI_BINARY_DIR}/bin)
    else()
      set(output_dir ${DCMQI_CMAKE_${type}_OUTPUT_DIRECTORY})
    endif()
  endif()
  set(CMAKE_${type}_OUTPUT_DIRECTORY ${output_dir} CACHE INTERNAL "Single output directory for building all libraries.")
endforeach()

#-----------------------------------------------------------------------------
# DCMQI version number
#
include(dcmqiVersionFromGit)
set(DCMQI_VERSION
    "${DCMQI_VERSION_MAJOR}.${DCMQI_VERSION_MINOR}.${DCMQI_VERSION_PATCH}")

set(DCMQI_LATEST_TAG "latest")

# Append the library version information to the library target
# properties.  A parent project may set its own properties and/or may
# block this.
if(NOT DCMQI_NO_LIBRARY_VERSION)
  set(DCMQI_LIBRARY_PROPERTIES ${DCMQI_LIBRARY_PROPERTIES}
    VERSION "${DCMQI_VERSION}"
    SOVERSION "${DCMQI_VERSION_MAJOR}.${DCMQI_VERSION_MINOR}"
    )
endif()

#-----------------------------------------------------------------------------
# Install directories, used for install rules.
#
if(NOT DCMQI_INSTALL_BIN_DIR)
  set(DCMQI_INSTALL_BIN_DIR "bin")
endif()
if(NOT DCMQI_INSTALL_LIB_DIR)
  set(DCMQI_INSTALL_LIB_DIR "lib/dcmqi-${DCMQI_VERSION_MAJOR}.${DCMQI_VERSION_MINOR}")
endif()
if(NOT DCMQI_INSTALL_CMAKE_DIR)
  set(DCMQI_INSTALL_CMAKE_DIR "lib/dcmqi-${DCMQI_VERSION_MAJOR}.${DCMQI_VERSION_MINOR}/CMake")
endif()
if(NOT DCMQI_INSTALL_INCLUDE_DIR)
  set(DCMQI_INSTALL_INCLUDE_DIR "include/dcmqi-${DCMQI_VERSION_MAJOR}.${DCMQI_VERSION_MINOR}")
endif()
if(NOT DCMQI_INSTALL_DOC_DIR)
  set(DCMQI_INSTALL_DOC_DIR "doc")
endif()

mark_as_superbuild(
  DCMQI_INSTALL_BIN_DIR:STRING
  DCMQI_INSTALL_LIB_DIR:STRING
  DCMQI_INSTALL_CMAKE_DIR:STRING
  DCMQI_INSTALL_INCLUDE_DIR:STRING
  DCMQI_INSTALL_DOC_DIR:STRING
  )

#-----------------------------------------------------------------------------
# Other options

# macOS rpath
if(NOT DEFINED CMAKE_MACOSX_RPATH)
  set(CMAKE_MACOSX_RPATH 1)
endif()
mark_as_superbuild(
  VARS CMAKE_MACOSX_RPATH:BOOL
  ALL_PROJECTS
  )

#-----------------------------------------------------------------------------
# Dependencies
#

# JsonCpp
# By default the copy bundled with dcmqi is compiled into the library. With
# DCMQI_USE_SYSTEM_JSONCPP, an installed JsonCpp is found with
# CMake/FindJsonCpp.cmake, which takes JsonCpp_ROOT, or JsonCpp_INCLUDE_DIR and
# JsonCpp_LIBRARY as given.
set(_default OFF)
if(JsonCpp_INCLUDE_DIR AND JsonCpp_LIBRARY)
  # Before the option existed, setting both variables selected an installed JsonCpp.
  set(_default ON)
endif()
option(DCMQI_USE_SYSTEM_JSONCPP "Use an installed JsonCpp instead of the copy bundled with ${PROJECT_NAME}." ${_default})
mark_as_superbuild(DCMQI_USE_SYSTEM_JSONCPP:BOOL)
if(DCMQI_USE_SYSTEM_JSONCPP)
  # MODULE: CMake/FindJsonCpp.cmake sets the variables used below; the config
  # package JsonCpp installs only defines targets.
  find_package(JsonCpp MODULE REQUIRED)
  if(NOT EXISTS "${JsonCpp_INCLUDE_DIR}/json/json.h")
    message(FATAL_ERROR "JsonCpp_INCLUDE_DIR is set to ${JsonCpp_INCLUDE_DIR}, which does not contain json/json.h")
  endif()
  if(NOT EXISTS "${JsonCpp_LIBRARY}")
    message(FATAL_ERROR "JsonCpp_LIBRARY is set to ${JsonCpp_LIBRARY}, which does not exist")
  endif()
endif()
set(_msg "Checking if using built-in JsonCpp")
message(STATUS ${_msg})
if(DCMQI_USE_SYSTEM_JSONCPP)
  set(DCMQI_BUILTIN_JSONCPP 0)
  message(STATUS "${_msg} - no")
else()
  set(DCMQI_BUILTIN_JSONCPP 1)
  message(STATUS "${_msg} - yes")
endif()
mark_as_superbuild(JsonCpp_INCLUDE_DIR:PATH)
mark_as_superbuild(JsonCpp_LIBRARY:FILEPATH)
mark_as_superbuild(DCMQI_BUILTIN_JSONCPP:BOOL)

# TCLAP (header-only, used by the command-line parsing code of the applications)
set(TCLAP_INCLUDE_DIR "" CACHE PATH
  "Directory containing tclap/CmdLine.h. If empty, the copy of TCLAP bundled with ${PROJECT_NAME} is used.")
mark_as_advanced(TCLAP_INCLUDE_DIR)
set(_msg "Checking if using built-in TCLAP")
message(STATUS ${_msg})
if(TCLAP_INCLUDE_DIR)
  if(NOT EXISTS "${TCLAP_INCLUDE_DIR}/tclap/CmdLine.h")
    message(FATAL_ERROR "TCLAP_INCLUDE_DIR is set to ${TCLAP_INCLUDE_DIR}, which does not contain tclap/CmdLine.h")
  endif()
  set(DCMQI_TCLAP_INCLUDE_DIR ${TCLAP_INCLUDE_DIR})
  message(STATUS "${_msg} - no")
else()
  set(DCMQI_TCLAP_INCLUDE_DIR ${DCMQI_SOURCE_DIR}/tclap)
  message(STATUS "${_msg} - yes")
endif()
mark_as_superbuild(TCLAP_INCLUDE_DIR:PATH)

# dcmqiGenerateCLP (apps/GenerateCLP) runs during the build. When cross-compiling,
# point this at a copy built for the build host.
set(DCMQI_GENERATECLP_EXECUTABLE "" CACHE FILEPATH
  "dcmqiGenerateCLP executable to run during the build instead of building it (for cross-compiling)")
mark_as_advanced(DCMQI_GENERATECLP_EXECUTABLE)
mark_as_superbuild(DCMQI_GENERATECLP_EXECUTABLE:FILEPATH)

# Python 3
if(BUILD_TESTING)
  find_package(Python3 COMPONENTS Interpreter REQUIRED)
  mark_as_superbuild(Python3_EXECUTABLE)
endif()

#-----------------------------------------------------------------------------
# Superbuild script
#

if(DCMQI_SUPERBUILD)
  include("${CMAKE_CURRENT_SOURCE_DIR}/SuperBuild.cmake")
  return()
endif()

#-----------------------------------------------------------------------------
# Dependencies
#

find_package(DCMTK NO_MODULE REQUIRED)

find_package(ITK NO_MODULE REQUIRED)
include(${ITK_USE_FILE})

set(export_targets TRUE)
if(DCMQI_SUPERBUILD_BINARY_DIR)
  string(FIND ${ITK_DIR}   "${DCMQI_SUPERBUILD_BINARY_DIR}" itk_here)
  string(FIND ${DCMTK_DIR} "${DCMQI_SUPERBUILD_BINARY_DIR}" dcmtk_here)

  if(NOT ${itk_here} EQUAL -1 OR NOT ${dcmtk_here} EQUAL -1)
    set(export_targets FALSE)
  endif()
endif()

#-----------------------------------------------------------------------------
# DCMQI library, applications and tests
#

add_subdirectory("libsrc")

if(DCMQI_BUILD_APPS)
  add_subdirectory("apps")
endif()

if(DCMQI_BUILD_DOC)
  add_subdirectory("doc")
endif()

#-----------------------------------------------------------------------------
# DCMQITargets
#

get_property(DCMQI_TARGETS GLOBAL PROPERTY DCMQI_TARGETS)
export(TARGETS ${DCMQI_TARGETS} FILE ${CMAKE_BINARY_DIR}/DCMQITargets.cmake)

#-----------------------------------------------------------------------------
# Version information
#
# Add target extracting version information. The target configures
# 'DCMQICPackOptions.cmake' and 'dcmqiVersionConfigure.h'
#
include(dcmqiConfigureVersionTarget)
add_dependencies(dcmqi dcmqiConfigureVersion)

#-----------------------------------------------------------------------------
# DCMQIConfig
#

# Configure 'DCMQIConfig.cmake'
include(CMakePackageConfigHelpers)

set(path_vars
  CONFIG_DIR_CONFIG
  DCMTK_DIR_CONFIG
  )

# For a build tree
set(CONFIG_DIR_CONFIG ${CMAKE_BINARY_DIR})
set(DCMTK_DIR_CONFIG ${DCMTK_DIR})
set(${PROJECT_NAME}_CONFIG_CODE "${${PROJECT_NAME}_CONFIG_CODE}####### Expanded from \@DCMQI_CONFIG_CODE\@ #######\n")
set(${PROJECT_NAME}_CONFIG_CODE "${${PROJECT_NAME}_CONFIG_CODE}find_package(DCMTK NO_MODULE REQUIRED)\n")
set(${PROJECT_NAME}_CONFIG_CODE "${${PROJECT_NAME}_CONFIG_CODE}find_package(ITK NO_MODULE REQUIRED)\n")
set(${PROJECT_NAME}_CONFIG_CODE "${${PROJECT_NAME}_CONFIG_CODE}set(DCMQI_BUILD_APPS ${DCMQI_BUILD_APPS})\n")
set(${PROJECT_NAME}_CONFIG_CODE "${${PROJECT_NAME}_CONFIG_CODE}##################################################")
set(_config ${CMAKE_BINARY_DIR}/${PROJECT_NAME}Config.cmake)
configure_package_config_file(
    CMake/${PROJECT_NAME}Config.cmake.in
    ${_config}
    INSTALL_DESTINATION ${CMAKE_BINARY_DIR}
    PATH_VARS
      ${path_vars}
    NO_CHECK_REQUIRED_COMPONENTS_MACRO
    )
set(CONFIG_DIR_CONFIG cmake)
set(_install_config ${CMAKE_BINARY_DIR}/CMakeFiles/${PROJECT_NAME}Config.cmake)
configure_package_config_file(
    CMake/${PROJECT_NAME}Config.cmake.in
    ${_install_config}
    INSTALL_DESTINATION ${CMAKE_BINARY_DIR}
    PATH_VARS
      ${path_vars}
    NO_CHECK_REQUIRED_COMPONENTS_MACRO
    )
write_basic_package_version_file(
    ${CMAKE_BINARY_DIR}/${PROJECT_NAME}ConfigVersion.cmake
    VERSION ${DCMQI_VERSION}
    COMPATIBILITY ExactVersion
    )

if(export_targets)
  install(EXPORT ${PROJECT_NAME}Targets
          DESTINATION cmake
          )
  install(FILES ${_install_config}
          DESTINATION cmake
          )
  install(FILES ${PROJECT_BINARY_DIR}/${PROJECT_NAME}ConfigVersion.cmake
          DESTINATION cmake
          )
  install(EXPORT ${PROJECT_NAME}Targets
          FILE ${PROJECT_NAME}Targets.cmake
          DESTINATION cmake
          )
  install(DIRECTORY ${PROJECT_BINARY_DIR}/include DESTINATION .)
endif()

#-----------------------------------------------------------------------------
# License notices
#
# Shipped with the applications in the RuntimeLibraries component, which is
# what the packages below contain. The TCLAP notice is required by its MIT
# license whenever the bundled copy is compiled into the applications.

install(FILES ${DCMQI_SOURCE_DIR}/LICENSE.txt
  DESTINATION ${DCMQI_INSTALL_DOC_DIR} COMPONENT RuntimeLibraries
  )
if(DCMQI_BUILD_APPS AND DCMQI_TCLAP_INCLUDE_DIR STREQUAL "${DCMQI_SOURCE_DIR}/tclap")
  install(FILES ${DCMQI_SOURCE_DIR}/tclap/COPYING
    DESTINATION ${DCMQI_INSTALL_DOC_DIR} RENAME TCLAP-COPYING.txt COMPONENT RuntimeLibraries
    )
endif()

#-----------------------------------------------------------------------------
# Packaging
#

set(CPACK_INSTALL_CMAKE_PROJECTS "${CPACK_INSTALL_CMAKE_PROJECTS};${CMAKE_BINARY_DIR};${PROJECT_NAME};RuntimeLibraries;/")

if(EXISTS "${DCMTK_DIR}/cmake_install.cmake")
  set(CPACK_INSTALL_CMAKE_PROJECTS "${CPACK_INSTALL_CMAKE_PROJECTS};${DCMTK_DIR};DCMTK;shlib;/")
endif()
if(EXISTS "${ITK_DIR}/cmake_install.cmake")
  set(CPACK_INSTALL_CMAKE_PROJECTS "${CPACK_INSTALL_CMAKE_PROJECTS};${ITK_DIR};ITK;RuntimeLibraries;/")
endif()
set(CPACK_PACKAGE_NAME "dcmqi")
set(CPACK_PACKAGE_VENDOR "Quantitative Image Informatics for Cancer Research (QIICR)")
set(CPACK_PACKAGE_VERSION_MAJOR ${DCMQI_VERSION_MAJOR})
set(CPACK_PACKAGE_VERSION_MINOR ${DCMQI_VERSION_MINOR})
set(CPACK_PACKAGE_VERSION_PATCH ${DCMQI_VERSION_PATCH})
# Normalized name of the architecture being built for. Visual Studio generators encode
# the target in the generator platform (-A), which is authoritative when it differs from
# the host, so it takes precedence over CMAKE_SYSTEM_PROCESSOR where it is set.
set(_target_arch "${CMAKE_SYSTEM_PROCESSOR}")
if(CMAKE_GENERATOR_PLATFORM)
  set(_target_arch "${CMAKE_GENERATOR_PLATFORM}")
endif()
string(TOLOWER "${_target_arch}" _target_arch)
set(_target_is_arm64 FALSE)
if(_target_arch STREQUAL "arm64" OR _target_arch STREQUAL "aarch64")
  set(_target_is_arm64 TRUE)
endif()
if(CMAKE_SYSTEM_NAME MATCHES "Darwin")
  set(CPACK_SYSTEM_NAME "mac-${CMAKE_SYSTEM_PROCESSOR}")
elseif(CMAKE_SYSTEM_NAME MATCHES "Linux")
  # The x86_64 package has always been published without an architecture suffix. It is
  # deliberately left that way so existing download URLs keep working; only the newer
  # architectures are qualified.
  if(_target_is_arm64)
    set(CPACK_SYSTEM_NAME "linux-arm64")
  else()
    set(CPACK_SYSTEM_NAME "linux")
  endif()
elseif(CMAKE_SYSTEM_NAME MATCHES "Windows")
  # Same rationale as Linux: "win64" keeps meaning x86_64.
  #
  # CI does not build Windows arm64 yet -- ITK's vendored GDCM does not compile for ARM64
  # with MSVC -- but an ARM64 target is 64-bit, so without this branch such a build would
  # silently produce a package named "win64" holding arm64 binaries. The check costs
  # nothing and keeps a local ARM64 build honestly labelled.
  if(_target_is_arm64)
    set(CPACK_SYSTEM_NAME "win-arm64")
  elseif(CMAKE_SIZEOF_VOID_P EQUAL 8)
    set(CPACK_SYSTEM_NAME win64)
  else()
    set(CPACK_SYSTEM_NAME win32)
  endif()
endif()
set(CPACK_PACKAGE_FILE_NAME "${CPACK_PACKAGE_NAME}-${DCMQI_VERSION}-${CPACK_SYSTEM_NAME}")
set(CPACK_PACKAGE_DESCRIPTION_FILE ${CMAKE_CURRENT_SOURCE_DIR}/README.md)
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "dcmqi (DICOM (dcm) for Quantitative Imaging (qi)) is a collection of libraries and command line tools with minimum dependencies to support standardized communication of quantitative image analysis research data using DICOM standard.")
if(UNIX)
  set(CPACK_GENERATOR "TGZ")
elseif(WIN32)
  set(CPACK_GENERATOR "ZIP")
endif()
if(NOT DEFINED DCMQI_CPACK_PROJECT_CONFIG_FILE)
  message(FATAL_ERROR "DCMQI_CPACK_PROJECT_CONFIG_FILE is not defined")
endif()
set(CPACK_PROJECT_CONFIG_FILE "${DCMQI_CPACK_PROJECT_CONFIG_FILE}")
include(CPack)
