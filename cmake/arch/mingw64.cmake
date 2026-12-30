set(CMAKE_SYSTEM_NAME Windows)
set(CMAKE_SYSTEM_PROCESSOR x86_64)
set(QT_HOST_PATH "/usr")

# Qt загружает toolchain при find_package(). Передаём ему этот файл,
# чтобы сохранить выбранные компиляторы для вложенных проектов.
if(NOT QT_CHAINLOAD_TOOLCHAIN_FILE)
  set(QT_CHAINLOAD_TOOLCHAIN_FILE "${CMAKE_CURRENT_LIST_FILE}")
endif()

set(TOOLCHAIN_PREFIX x86_64-w64-mingw32)

# Вложенные проекты и try_compile получают полные пути к инструментам MinGW.
find_program(
  CMAKE_C_COMPILER
  NAMES ${TOOLCHAIN_PREFIX}-gcc REQUIRED
  NO_CMAKE_FIND_ROOT_PATH)
find_program(
  CMAKE_CXX_COMPILER
  NAMES ${TOOLCHAIN_PREFIX}-g++ REQUIRED
  NO_CMAKE_FIND_ROOT_PATH)
find_program(
  CMAKE_RC_COMPILER
  NAMES ${TOOLCHAIN_PREFIX}-windres REQUIRED
  NO_CMAKE_FIND_ROOT_PATH)
list(APPEND CMAKE_TRY_COMPILE_PLATFORM_VARIABLES CMAKE_C_COMPILER
     CMAKE_CXX_COMPILER CMAKE_RC_COMPILER)

# Fedora's mingw64-gcc reports a sysroot of /usr/<prefix>/sys-root, with
# headers/libs actually living one level deeper, under .../sys-root/mingw.
# Debian/Ubuntu's gcc-mingw-w64-x86-64 has no such extra nesting: headers/libs
# live directly under /usr/<prefix>. Detect which layout is in use instead of
# hardcoding one distro's convention.
execute_process(
  COMMAND "${CMAKE_C_COMPILER}" -print-sysroot
  OUTPUT_VARIABLE MINGW_SYSROOT
  OUTPUT_STRIP_TRAILING_WHITESPACE)
if(NOT MINGW_SYSROOT)
  set(MINGW_SYSROOT "/usr/${TOOLCHAIN_PREFIX}")
elseif(IS_DIRECTORY "${MINGW_SYSROOT}/mingw")
  set(MINGW_SYSROOT "${MINGW_SYSROOT}/mingw")
endif()

set(CMAKE_FIND_ROOT_PATH ${MINGW_SYSROOT})
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)
