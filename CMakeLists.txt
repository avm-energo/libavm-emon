cmake_minimum_required(VERSION 3.25)

set(AVM_EMON_VERSION 2.1.1)
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_SOURCE_DIR
   AND DEFINED ENV{AVM_PROJECT_VERSION}) # cmake-lint: disable=W0106
  if(NOT "$ENV{AVM_PROJECT_VERSION}" STREQUAL "")
    set(AVM_EMON_VERSION "$ENV{AVM_PROJECT_VERSION}")
  endif()
endif()

project(
  libavm-emon
  VERSION ${AVM_EMON_VERSION}
  LANGUAGES CXX
  DESCRIPTION "EM-3.1KM (EMon) power-quality meter protocol library"
  HOMEPAGE_URL "https://git.avmenergo.ru/avm-energo/libavm-emon")

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

find_package(Qt6 REQUIRED COMPONENTS Core SerialPort)

set(EMON_PUBLIC_HEADERS
    include/libavm-emon/Calibration.h include/libavm-emon/Device.h
    include/libavm-emon/Exceptions.h include/libavm-emon/Types.h
    include/libavm-emon/emon_export.h)

set(EMON_SOURCES
    src/Calibration.cpp
    src/Codecs.cpp
    src/Codecs.h
    src/Constants.h
    src/Crc.cpp
    src/Crc.h
    src/D2xxPort.cpp
    src/D2xxPort.h
    src/Device.cpp
    src/Frame.cpp
    src/Frame.h
    src/Transport.cpp
    src/Transport.h
    ${EMON_PUBLIC_HEADERS})

add_library(${PROJECT_NAME} ${EMON_SOURCES})
set(EMON_INSTALL_TARGETS ${PROJECT_NAME})

if(BUILD_SHARED_LIBS)
  target_compile_definitions(
    ${PROJECT_NAME}
    PRIVATE EMON_EXPORTS
    INTERFACE EMON_IMPORTS)
  if(PROJECT_IS_TOP_LEVEL)
    add_library(${PROJECT_NAME}-static STATIC ${EMON_SOURCES})
    target_compile_definitions(${PROJECT_NAME}-static PUBLIC HAVE_STATIC_BUILD)
    if(NOT MSVC)
      set_target_properties(${PROJECT_NAME}-static PROPERTIES OUTPUT_NAME
                                                              ${PROJECT_NAME})
    endif()
    list(APPEND EMON_INSTALL_TARGETS ${PROJECT_NAME}-static)
  endif()
else()
  target_compile_definitions(${PROJECT_NAME} PUBLIC HAVE_STATIC_BUILD)
endif()

set_target_properties(
  ${PROJECT_NAME} PROPERTIES VERSION ${PROJECT_VERSION}
                             SOVERSION ${PROJECT_VERSION_MAJOR})

foreach(emon_target IN LISTS EMON_INSTALL_TARGETS)
  set_target_properties(
    ${emon_target}
    PROPERTIES AUTOMOC ON
               POSITION_INDEPENDENT_CODE ON
               PREFIX "")
  target_compile_features(${emon_target} PUBLIC cxx_std_17)
  target_compile_definitions(${emon_target} PUBLIC CMAKE_CONFIG)
  target_include_directories(
    ${emon_target}
    PUBLIC "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>"
           "$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>")
  target_link_libraries(${emon_target} PUBLIC Qt6::Core Qt6::SerialPort)
  if(MSVC)
    target_compile_options(${emon_target} PRIVATE /W4)
  else()
    target_compile_options(${emon_target} PRIVATE -Wall -Wextra -Wpedantic
                                                  -Wno-nullability-extension)
  endif()
endforeach()

if(PROJECT_IS_TOP_LEVEL)
  add_subdirectory(tests)
  add_subdirectory(examples)
endif()

set(PROJECT_INSTALL_CMAKEDIR
    "${CMAKE_INSTALL_LIBDIR}/cmake/${PROJECT_NAME}"
    CACHE STRING "Path to ${PROJECT_NAME} CMake files")

install(
  TARGETS ${EMON_INSTALL_TARGETS}
  EXPORT ${PROJECT_NAME}_Targets
  RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR} COMPONENT runtime
  LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
          COMPONENT runtime
          NAMELINK_COMPONENT dev
  ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR} COMPONENT dev)

install(
  DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/include/"
  DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
  COMPONENT dev
  FILES_MATCHING
  PATTERN "*.h")

write_basic_package_version_file(
  "${PROJECT_BINARY_DIR}/${PROJECT_NAME}ConfigVersion.cmake"
  VERSION ${PROJECT_VERSION}
  COMPATIBILITY SameMajorVersion)

configure_package_config_file(
  "${CMAKE_CURRENT_SOURCE_DIR}/cmake/${PROJECT_NAME}Config.cmake.in"
  "${PROJECT_BINARY_DIR}/${PROJECT_NAME}Config.cmake"
  INSTALL_DESTINATION "${PROJECT_INSTALL_CMAKEDIR}")

install(
  EXPORT ${PROJECT_NAME}_Targets
  FILE ${PROJECT_NAME}Targets.cmake
  NAMESPACE ${PROJECT_NAME}::
  DESTINATION "${PROJECT_INSTALL_CMAKEDIR}"
  COMPONENT dev)

install(
  FILES "${PROJECT_BINARY_DIR}/${PROJECT_NAME}Config.cmake"
        "${PROJECT_BINARY_DIR}/${PROJECT_NAME}ConfigVersion.cmake"
  DESTINATION "${PROJECT_INSTALL_CMAKEDIR}"
  COMPONENT dev)

if(PROJECT_IS_TOP_LEVEL)
  include(cmake/cpack-options.cmake)
endif()
