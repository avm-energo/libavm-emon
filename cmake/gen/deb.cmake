# Настройка генератора Debian
# https://cmake.org/cmake/help/latest/cpack_gen/deb.html

# Чтобы dev зависил от runtime
set(CPACK_DEBIAN_ENABLE_COMPONENT_DEPENDS ON)
set(CPACK_DEBIAN_COMPRESSION_TYPE "zstd")
# Автоматическая генерация файла shlibs
set(CPACK_DEBIAN_PACKAGE_GENERATE_SHLIBS ON)
# Настройка версионирования для файла shlibs
set(CPACK_DEBIAN_PACKAGE_GENERATE_SHLIBS_POLICY ">=")

# Запускаем скрипт для загрузки ченжлога в пакет
if(CI_COMMIT_TAG MATCHES "^release-")
  list(APPEND CPACK_PRE_BUILD_SCRIPTS
       "${PROJECT_SOURCE_DIR}/cmake/changelog.cmake")
endif()

# Добавить каталоги сборки FetchContent в пути поиска dpkg-shlibdeps
if(FETCHCONTENT_BASE_DIR)
  file(GLOB dependency_build_dirs "${FETCHCONTENT_BASE_DIR}/*-build")
  foreach(dependency_build_dir IN LISTS dependency_build_dirs)
    if(IS_DIRECTORY "${dependency_build_dir}")
      list(APPEND CPACK_DEBIAN_PACKAGE_SHLIBDEPS_PRIVATE_DIRS
           "${dependency_build_dir}")
    endif()
  endforeach()
endif()

# Системные пакеты разработки, нужные потребителю Config.cmake
set(CPACK_DEBIAN_DEV_PACKAGE_DEPENDS qt6-base-dev qt6-serialport-dev)
list(JOIN CPACK_DEBIAN_DEV_PACKAGE_DEPENDS ", "
     CPACK_DEBIAN_DEV_PACKAGE_DEPENDS)

# Настройка runtime-пакета
set(CPACK_DEBIAN_RUNTIME_PACKAGE_NAME ${PROJECT_NAME})
# Тип пакета
set(CPACK_DEBIAN_RUNTIME_PACKAGE_SECTION libs)
# Автоматический поиск зависимостей
set(CPACK_DEBIAN_RUNTIME_PACKAGE_SHLIBDEPS ON)
# Имя конечного файла
set(CPACK_DEBIAN_RUNTIME_FILE_NAME
    "${CPACK_DEBIAN_RUNTIME_PACKAGE_NAME}_\
${CPACK_PACKAGE_VERSION}_\
${DISTRO_TAG}_\
${CPACK_DEBIAN_PACKAGE_ARCHITECTURE}.deb")

# Настройка dev-пакета
set(CPACK_DEBIAN_DEV_PACKAGE_NAME ${PROJECT_NAME}-dev)
# Тип пакета
set(CPACK_DEBIAN_DEV_PACKAGE_SECTION libdevel)
# Имя конечного файла
set(CPACK_DEBIAN_DEV_FILE_NAME
    "${CPACK_DEBIAN_DEV_PACKAGE_NAME}_\
${CPACK_PACKAGE_VERSION}_\
${DISTRO_TAG}_\
${CPACK_DEBIAN_PACKAGE_ARCHITECTURE}.deb")
