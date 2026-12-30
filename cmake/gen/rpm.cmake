# Настройка генератора RPM
# https://cmake.org/cmake/help/latest/cpack_gen/rpm.html

# Какой дистрибутив
set(CPACK_RPM_PACKAGE_RELEASE_DIST ${DISTRO_TAG})
set(CPACK_RPM_PACKAGE_LICENSE "GPL-3.0-only")
set(CPACK_RPM_COMPRESSION_TYPE "zstd")
# Исключаем директории как собственность пакета
set(CPACK_RPM_EXCLUDE_FROM_AUTO_FILELIST_ADDITION /usr/lib/cmake
                                                  /usr/lib64/cmake)

# Добавляем ченжлог
if(CI_COMMIT_TAG MATCHES "^release-")
  set(CPACK_RPM_CHANGELOG_FILE "${PROJECT_SOURCE_DIR}/changelogs/rpm/changelog")
else()
  # Иначе CPack добавит собственную запись в историю RPM.
  set(CPACK_RPM_CHANGELOG_FILE "/dev/null")
endif()

# Системные пакеты разработки, нужные потребителю Config.cmake
set(_rpm_dev_requires qt6-qtbase-devel qt6-qtserialport-devel)
if(BUILD_SHARED_LIBS)
  list(PREPEND _rpm_dev_requires "${PROJECT_NAME} = ${PROJECT_VERSION}")
endif()
string(JOIN ", " CPACK_RPM_DEV_PACKAGE_REQUIRES ${_rpm_dev_requires})

# Настройка runtime-пакета
set(CPACK_RPM_RUNTIME_PACKAGE_NAME ${PROJECT_NAME})
set(CPACK_RPM_RUNTIME_FILE_NAME
    "${CPACK_RPM_RUNTIME_PACKAGE_NAME}-\
${CPACK_PACKAGE_VERSION}.\
${DISTRO_TAG}.\
${CPACK_RPM_PACKAGE_ARCHITECTURE}.rpm")

# Настройка devel-пакета
set(CPACK_RPM_DEV_PACKAGE_NAME ${PROJECT_NAME}-devel)
set(CPACK_RPM_DEV_FILE_NAME
    "${CPACK_RPM_DEV_PACKAGE_NAME}-\
${CPACK_PACKAGE_VERSION}.\
${DISTRO_TAG}.\
${CPACK_RPM_PACKAGE_ARCHITECTURE}.rpm")
