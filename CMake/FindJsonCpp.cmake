#[=======================================================================[.rst:
FindJsonCpp
-----------

Find an installed JsonCpp (https://github.com/open-source-parsers/jsoncpp).

Only the header and the library are looked up, so any install works: CMake or
Meson builds of JsonCpp, and Linux distribution packages that put the headers
in ``include/jsoncpp``. To search a prefix that is not searched by default,
set ``JsonCpp_ROOT`` or ``CMAKE_PREFIX_PATH``. To skip the search, set
``JsonCpp_INCLUDE_DIR`` and ``JsonCpp_LIBRARY``.

Result variables:

``JsonCpp_FOUND``
  True if both the header and the library were found.
``JsonCpp_VERSION``
  The version, read from ``json/version.h``, if that header exists.

Cache variables:

``JsonCpp_INCLUDE_DIR``
  The directory containing ``json/json.h``.
``JsonCpp_LIBRARY``
  The JsonCpp library.
#]=======================================================================]

find_path(JsonCpp_INCLUDE_DIR
  NAMES json/json.h
  PATH_SUFFIXES jsoncpp
  DOC "Directory containing json/json.h of JsonCpp"
  )

find_library(JsonCpp_LIBRARY
  NAMES jsoncpp jsoncpp_static
  DOC "JsonCpp library"
  )

unset(JsonCpp_VERSION)
if(JsonCpp_INCLUDE_DIR AND EXISTS "${JsonCpp_INCLUDE_DIR}/json/version.h")
  file(STRINGS "${JsonCpp_INCLUDE_DIR}/json/version.h" _jsoncpp_version_line
    REGEX "^#[ \t]*define[ \t]+JSONCPP_VERSION_STRING[ \t]+\"[^\"]+\""
    )
  if(_jsoncpp_version_line MATCHES "\"([^\"]+)\"")
    set(JsonCpp_VERSION "${CMAKE_MATCH_1}")
  endif()
  unset(_jsoncpp_version_line)
endif()

include(FindPackageHandleStandardArgs)
find_package_handle_standard_args(JsonCpp
  REQUIRED_VARS JsonCpp_LIBRARY JsonCpp_INCLUDE_DIR
  VERSION_VAR JsonCpp_VERSION
  REASON_FAILURE_MESSAGE
    "Set JsonCpp_ROOT to the prefix JsonCpp is installed in, or set JsonCpp_INCLUDE_DIR and JsonCpp_LIBRARY."
  )

mark_as_advanced(JsonCpp_INCLUDE_DIR JsonCpp_LIBRARY)
