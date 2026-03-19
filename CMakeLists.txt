cmake_minimum_required(VERSION 3.21)

project(clargs VERSION 0.1.0 LANGUAGES CXX)

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

option(CLARGS_BUILD_TESTS "Build clargs tests" ON)
option(CLARGS_BUILD_EXAMPLES "Build clargs examples" ON)

add_library(clargs
  src/command.cpp
  src/conversion.cpp
  src/error.cpp
  src/parser.cpp
  src/result.cpp
)

add_library(clargs::clargs ALIAS clargs)

target_compile_features(clargs PUBLIC cxx_std_17)
target_include_directories(clargs
  PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)

if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
  target_compile_options(clargs PRIVATE -Wall -Wextra -Wpedantic)
elseif(MSVC)
  target_compile_options(clargs PRIVATE /W4 /permissive-)
endif()

if(CLARGS_BUILD_EXAMPLES)
  add_executable(clargs_basic examples/basic.cpp)
  target_link_libraries(clargs_basic PRIVATE clargs::clargs)

  add_executable(clargs_repeated_and_validated examples/repeated_and_validated.cpp)
  target_link_libraries(clargs_repeated_and_validated PRIVATE clargs::clargs)

  add_executable(clargs_custom_type examples/custom_type.cpp)
  target_link_libraries(clargs_custom_type PRIVATE clargs::clargs)

  add_executable(clargs_subcommands examples/subcommands.cpp)
  target_link_libraries(clargs_subcommands PRIVATE clargs::clargs)
endif()

if(CLARGS_BUILD_TESTS)
  enable_testing()
  add_executable(clargs_smoke_test tests/smoke.cpp)
  target_link_libraries(clargs_smoke_test PRIVATE clargs::clargs)
  add_test(NAME clargs_smoke_test COMMAND clargs_smoke_test)
endif()

install(TARGETS clargs
  EXPORT clargsTargets
  ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
  LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
  RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

install(DIRECTORY include/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})

install(EXPORT clargsTargets
  FILE clargsTargets.cmake
  NAMESPACE clargs::
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/clargs
)

configure_package_config_file(
  cmake/clargsConfig.cmake.in
  ${CMAKE_CURRENT_BINARY_DIR}/clargsConfig.cmake
  INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/clargs
)

write_basic_package_version_file(
  ${CMAKE_CURRENT_BINARY_DIR}/clargsConfigVersion.cmake
  VERSION ${PROJECT_VERSION}
  COMPATIBILITY SameMajorVersion
)

install(
  FILES
    ${CMAKE_CURRENT_BINARY_DIR}/clargsConfig.cmake
    ${CMAKE_CURRENT_BINARY_DIR}/clargsConfigVersion.cmake
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/clargs
)
