
#-----------------------------------------------------------------------------

#
# DCMQI
#
if(NOT DCMQI_SOURCE_DIR AND NOT Slicer_SOURCE_DIR)
  find_package(DCMQI REQUIRED)
endif()

#
# SlicerExecutionModel
#
find_package(SlicerExecutionModel REQUIRED)
include(${SlicerExecutionModel_USE_FILE})

#-----------------------------------------------------------------------------
set(MODULE_NAME segimage2itkimage)

#-----------------------------------------------------------------------------
configure_file(${MODULE_NAME}.xml.in ${MODULE_NAME}.xml @ONLY)
SEMMacroBuildCLI(
  NAME ${MODULE_NAME}
  CLI_XML_FILE "${CMAKE_CURRENT_BINARY_DIR}/${MODULE_NAME}.xml"
  TARGET_LIBRARIES dcmqi
  EXECUTABLE_ONLY
  )

if(WIN32)
  # Due to name clash of "max" macro, build may fail error on Windows without defining NOMINMAX.
  target_compile_definitions(${MODULE_NAME}Lib PRIVATE NOMINMAX)
endif()

#-----------------------------------------------------------------------------
set(MODULE_NAME itkimage2segimage)

#-----------------------------------------------------------------------------
configure_file(${MODULE_NAME}.xml.in ${MODULE_NAME}.xml @ONLY)
SEMMacroBuildCLI(
  NAME ${MODULE_NAME}
  CLI_XML_FILE "${CMAKE_CURRENT_BINARY_DIR}/${MODULE_NAME}.xml"
  TARGET_LIBRARIES dcmqi
  EXECUTABLE_ONLY
  )

if(WIN32)
  # Due to name clash of "max" macro, build may fail error on Windows without defining NOMINMAX.
  target_compile_definitions(${MODULE_NAME}Lib PRIVATE NOMINMAX)
endif()

#-----------------------------------------------------------------------------
set(MODULE_NAME bin2labelsegimage)

#-----------------------------------------------------------------------------
configure_file(${MODULE_NAME}.xml.in ${MODULE_NAME}.xml @ONLY)
SEMMacroBuildCLI(
  NAME ${MODULE_NAME}
  CLI_XML_FILE "${CMAKE_CURRENT_BINARY_DIR}/${MODULE_NAME}.xml"
  TARGET_LIBRARIES dcmqi
  EXECUTABLE_ONLY
  )

if(WIN32)
  # Due to name clash of "max" macro, build may fail error on Windows without defining NOMINMAX.
  target_compile_definitions(${MODULE_NAME}Lib PRIVATE NOMINMAX)
endif()

#-----------------------------------------------------------------------------
if(BUILD_TESTING)
  add_subdirectory(Testing)
endif()
