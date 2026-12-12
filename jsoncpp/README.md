# JsonCpp

Amalgamated source of JsonCpp 1.8.4 (`jsoncpp.cpp`, `json/json.h`,
`json/json-forwards.h`), compiled into the dcmqi library by default.

- Project: https://github.com/open-source-parsers/jsoncpp
- License: public domain or MIT, see the beginning of [jsoncpp.cpp](jsoncpp.cpp)

To build against an installed copy instead (e.g. Debian's `libjsoncpp-dev`),
set `DCMQI_USE_SYSTEM_JSONCPP=ON`. dcmqi then looks for the header and the
library with `find_package(JsonCpp)` ([FindJsonCpp.cmake](../CMake/FindJsonCpp.cmake)).
If JsonCpp is not installed in a default location, set `JsonCpp_ROOT` to its
install prefix, or set `JsonCpp_INCLUDE_DIR` (the directory containing
`json/json.h`) and `JsonCpp_LIBRARY` directly.
