# Install script for directory: D:/Agy_Deepscan/DeepScanRecover/build-vs2019/_deps/libjpeg-turbo-src

# Set the install prefix
if(NOT DEFINED CMAKE_INSTALL_PREFIX)
  set(CMAKE_INSTALL_PREFIX "c:/DeepScanRecover64")
endif()
string(REGEX REPLACE "/$" "" CMAKE_INSTALL_PREFIX "${CMAKE_INSTALL_PREFIX}")

# Set the install configuration name.
if(NOT DEFINED CMAKE_INSTALL_CONFIG_NAME)
  if(BUILD_TYPE)
    string(REGEX REPLACE "^[^A-Za-z0-9_]+" ""
           CMAKE_INSTALL_CONFIG_NAME "${BUILD_TYPE}")
  else()
    set(CMAKE_INSTALL_CONFIG_NAME "Release")
  endif()
  message(STATUS "Install configuration: \"${CMAKE_INSTALL_CONFIG_NAME}\"")
endif()

# Set the component getting installed.
if(NOT CMAKE_INSTALL_COMPONENT)
  if(COMPONENT)
    message(STATUS "Install component: \"${COMPONENT}\"")
    set(CMAKE_INSTALL_COMPONENT "${COMPONENT}")
  else()
    set(CMAKE_INSTALL_COMPONENT)
  endif()
endif()

# Is this installation the result of a crosscompile?
if(NOT DEFINED CMAKE_CROSSCOMPILING)
  set(CMAKE_CROSSCOMPILING "FALSE")
endif()

if(NOT CMAKE_INSTALL_LOCAL_ONLY)
  # Include the install script for the subdirectory.
  include("D:/Agy_Deepscan/DeepScanRecover/build-vs2019/_deps/libjpeg-turbo-build/md5/cmake_install.cmake")
endif()

if("x${CMAKE_INSTALL_COMPONENT}x" STREQUAL "xlibx" OR NOT CMAKE_INSTALL_COMPONENT)
  if("${CMAKE_INSTALL_CONFIG_NAME}" MATCHES "^([Dd][Ee][Bb][Uu][Gg])$")
    file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/lib" TYPE STATIC_LIBRARY FILES "D:/Agy_Deepscan/DeepScanRecover/build-vs2019/_deps/libjpeg-turbo-build/Debug/turbojpeg-static.lib")
  elseif("${CMAKE_INSTALL_CONFIG_NAME}" MATCHES "^([Rr][Ee][Ll][Ee][Aa][Ss][Ee])$")
    file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/lib" TYPE STATIC_LIBRARY FILES "D:/Agy_Deepscan/DeepScanRecover/build-vs2019/_deps/libjpeg-turbo-build/Release/turbojpeg-static.lib")
  elseif("${CMAKE_INSTALL_CONFIG_NAME}" MATCHES "^([Mm][Ii][Nn][Ss][Ii][Zz][Ee][Rr][Ee][Ll])$")
    file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/lib" TYPE STATIC_LIBRARY FILES "D:/Agy_Deepscan/DeepScanRecover/build-vs2019/_deps/libjpeg-turbo-build/MinSizeRel/turbojpeg-static.lib")
  elseif("${CMAKE_INSTALL_CONFIG_NAME}" MATCHES "^([Rr][Ee][Ll][Ww][Ii][Tt][Hh][Dd][Ee][Bb][Ii][Nn][Ff][Oo])$")
    file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/lib" TYPE STATIC_LIBRARY FILES "D:/Agy_Deepscan/DeepScanRecover/build-vs2019/_deps/libjpeg-turbo-build/RelWithDebInfo/turbojpeg-static.lib")
  endif()
endif()

if("x${CMAKE_INSTALL_COMPONENT}x" STREQUAL "xbinx" OR NOT CMAKE_INSTALL_COMPONENT)
  file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/bin" TYPE PROGRAM RENAME "tjbench.exe" FILES "D:/Agy_Deepscan/DeepScanRecover/build-vs2019/_deps/libjpeg-turbo-build/${CMAKE_INSTALL_CONFIG_NAME}/tjbench-static.exe")
endif()

if("x${CMAKE_INSTALL_COMPONENT}x" STREQUAL "xincludex" OR NOT CMAKE_INSTALL_COMPONENT)
  file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/include" TYPE FILE FILES "D:/Agy_Deepscan/DeepScanRecover/build-vs2019/_deps/libjpeg-turbo-src/turbojpeg.h")
endif()

if("x${CMAKE_INSTALL_COMPONENT}x" STREQUAL "xlibx" OR NOT CMAKE_INSTALL_COMPONENT)
  if("${CMAKE_INSTALL_CONFIG_NAME}" MATCHES "^([Dd][Ee][Bb][Uu][Gg])$")
    file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/lib" TYPE STATIC_LIBRARY FILES "D:/Agy_Deepscan/DeepScanRecover/build-vs2019/_deps/libjpeg-turbo-build/Debug/jpeg-static.lib")
  elseif("${CMAKE_INSTALL_CONFIG_NAME}" MATCHES "^([Rr][Ee][Ll][Ee][Aa][Ss][Ee])$")
    file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/lib" TYPE STATIC_LIBRARY FILES "D:/Agy_Deepscan/DeepScanRecover/build-vs2019/_deps/libjpeg-turbo-build/Release/jpeg-static.lib")
  elseif("${CMAKE_INSTALL_CONFIG_NAME}" MATCHES "^([Mm][Ii][Nn][Ss][Ii][Zz][Ee][Rr][Ee][Ll])$")
    file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/lib" TYPE STATIC_LIBRARY FILES "D:/Agy_Deepscan/DeepScanRecover/build-vs2019/_deps/libjpeg-turbo-build/MinSizeRel/jpeg-static.lib")
  elseif("${CMAKE_INSTALL_CONFIG_NAME}" MATCHES "^([Rr][Ee][Ll][Ww][Ii][Tt][Hh][Dd][Ee][Bb][Ii][Nn][Ff][Oo])$")
    file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/lib" TYPE STATIC_LIBRARY FILES "D:/Agy_Deepscan/DeepScanRecover/build-vs2019/_deps/libjpeg-turbo-build/RelWithDebInfo/jpeg-static.lib")
  endif()
endif()

if("x${CMAKE_INSTALL_COMPONENT}x" STREQUAL "xbinx" OR NOT CMAKE_INSTALL_COMPONENT)
  file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/bin" TYPE PROGRAM RENAME "cjpeg.exe" FILES "D:/Agy_Deepscan/DeepScanRecover/build-vs2019/_deps/libjpeg-turbo-build/${CMAKE_INSTALL_CONFIG_NAME}/cjpeg-static.exe")
endif()

if("x${CMAKE_INSTALL_COMPONENT}x" STREQUAL "xbinx" OR NOT CMAKE_INSTALL_COMPONENT)
  file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/bin" TYPE PROGRAM RENAME "djpeg.exe" FILES "D:/Agy_Deepscan/DeepScanRecover/build-vs2019/_deps/libjpeg-turbo-build/${CMAKE_INSTALL_CONFIG_NAME}/djpeg-static.exe")
endif()

if("x${CMAKE_INSTALL_COMPONENT}x" STREQUAL "xbinx" OR NOT CMAKE_INSTALL_COMPONENT)
  file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/bin" TYPE PROGRAM RENAME "jpegtran.exe" FILES "D:/Agy_Deepscan/DeepScanRecover/build-vs2019/_deps/libjpeg-turbo-build/${CMAKE_INSTALL_CONFIG_NAME}/jpegtran-static.exe")
endif()

if("x${CMAKE_INSTALL_COMPONENT}x" STREQUAL "xbinx" OR NOT CMAKE_INSTALL_COMPONENT)
  if("${CMAKE_INSTALL_CONFIG_NAME}" MATCHES "^([Dd][Ee][Bb][Uu][Gg])$")
    file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/bin" TYPE EXECUTABLE FILES "D:/Agy_Deepscan/DeepScanRecover/build-vs2019/_deps/libjpeg-turbo-build/Debug/rdjpgcom.exe")
  elseif("${CMAKE_INSTALL_CONFIG_NAME}" MATCHES "^([Rr][Ee][Ll][Ee][Aa][Ss][Ee])$")
    file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/bin" TYPE EXECUTABLE FILES "D:/Agy_Deepscan/DeepScanRecover/build-vs2019/_deps/libjpeg-turbo-build/Release/rdjpgcom.exe")
  elseif("${CMAKE_INSTALL_CONFIG_NAME}" MATCHES "^([Mm][Ii][Nn][Ss][Ii][Zz][Ee][Rr][Ee][Ll])$")
    file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/bin" TYPE EXECUTABLE FILES "D:/Agy_Deepscan/DeepScanRecover/build-vs2019/_deps/libjpeg-turbo-build/MinSizeRel/rdjpgcom.exe")
  elseif("${CMAKE_INSTALL_CONFIG_NAME}" MATCHES "^([Rr][Ee][Ll][Ww][Ii][Tt][Hh][Dd][Ee][Bb][Ii][Nn][Ff][Oo])$")
    file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/bin" TYPE EXECUTABLE FILES "D:/Agy_Deepscan/DeepScanRecover/build-vs2019/_deps/libjpeg-turbo-build/RelWithDebInfo/rdjpgcom.exe")
  endif()
endif()

if("x${CMAKE_INSTALL_COMPONENT}x" STREQUAL "xbinx" OR NOT CMAKE_INSTALL_COMPONENT)
  if("${CMAKE_INSTALL_CONFIG_NAME}" MATCHES "^([Dd][Ee][Bb][Uu][Gg])$")
    file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/bin" TYPE EXECUTABLE FILES "D:/Agy_Deepscan/DeepScanRecover/build-vs2019/_deps/libjpeg-turbo-build/Debug/wrjpgcom.exe")
  elseif("${CMAKE_INSTALL_CONFIG_NAME}" MATCHES "^([Rr][Ee][Ll][Ee][Aa][Ss][Ee])$")
    file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/bin" TYPE EXECUTABLE FILES "D:/Agy_Deepscan/DeepScanRecover/build-vs2019/_deps/libjpeg-turbo-build/Release/wrjpgcom.exe")
  elseif("${CMAKE_INSTALL_CONFIG_NAME}" MATCHES "^([Mm][Ii][Nn][Ss][Ii][Zz][Ee][Rr][Ee][Ll])$")
    file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/bin" TYPE EXECUTABLE FILES "D:/Agy_Deepscan/DeepScanRecover/build-vs2019/_deps/libjpeg-turbo-build/MinSizeRel/wrjpgcom.exe")
  elseif("${CMAKE_INSTALL_CONFIG_NAME}" MATCHES "^([Rr][Ee][Ll][Ww][Ii][Tt][Hh][Dd][Ee][Bb][Ii][Nn][Ff][Oo])$")
    file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/bin" TYPE EXECUTABLE FILES "D:/Agy_Deepscan/DeepScanRecover/build-vs2019/_deps/libjpeg-turbo-build/RelWithDebInfo/wrjpgcom.exe")
  endif()
endif()

if("x${CMAKE_INSTALL_COMPONENT}x" STREQUAL "xdocx" OR NOT CMAKE_INSTALL_COMPONENT)
  file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/doc" TYPE FILE FILES
    "D:/Agy_Deepscan/DeepScanRecover/build-vs2019/_deps/libjpeg-turbo-src/README.ijg"
    "D:/Agy_Deepscan/DeepScanRecover/build-vs2019/_deps/libjpeg-turbo-src/README.md"
    "D:/Agy_Deepscan/DeepScanRecover/build-vs2019/_deps/libjpeg-turbo-src/example.c"
    "D:/Agy_Deepscan/DeepScanRecover/build-vs2019/_deps/libjpeg-turbo-src/tjexample.c"
    "D:/Agy_Deepscan/DeepScanRecover/build-vs2019/_deps/libjpeg-turbo-src/libjpeg.txt"
    "D:/Agy_Deepscan/DeepScanRecover/build-vs2019/_deps/libjpeg-turbo-src/structure.txt"
    "D:/Agy_Deepscan/DeepScanRecover/build-vs2019/_deps/libjpeg-turbo-src/usage.txt"
    "D:/Agy_Deepscan/DeepScanRecover/build-vs2019/_deps/libjpeg-turbo-src/wizard.txt"
    "D:/Agy_Deepscan/DeepScanRecover/build-vs2019/_deps/libjpeg-turbo-src/LICENSE.md"
    )
endif()

if("x${CMAKE_INSTALL_COMPONENT}x" STREQUAL "xlibx" OR NOT CMAKE_INSTALL_COMPONENT)
  file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/lib/pkgconfig" TYPE FILE FILES "D:/Agy_Deepscan/DeepScanRecover/build-vs2019/_deps/libjpeg-turbo-build/pkgscripts/libjpeg.pc")
endif()

if("x${CMAKE_INSTALL_COMPONENT}x" STREQUAL "xlibx" OR NOT CMAKE_INSTALL_COMPONENT)
  file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/lib/pkgconfig" TYPE FILE FILES "D:/Agy_Deepscan/DeepScanRecover/build-vs2019/_deps/libjpeg-turbo-build/pkgscripts/libturbojpeg.pc")
endif()

if("x${CMAKE_INSTALL_COMPONENT}x" STREQUAL "xlibx" OR NOT CMAKE_INSTALL_COMPONENT)
  file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/lib/cmake/DeepScanRecover" TYPE FILE FILES
    "D:/Agy_Deepscan/DeepScanRecover/build-vs2019/_deps/libjpeg-turbo-build/pkgscripts/DeepScanRecoverConfig.cmake"
    "D:/Agy_Deepscan/DeepScanRecover/build-vs2019/_deps/libjpeg-turbo-build/pkgscripts/DeepScanRecoverConfigVersion.cmake"
    )
endif()

if("x${CMAKE_INSTALL_COMPONENT}x" STREQUAL "xlibx" OR NOT CMAKE_INSTALL_COMPONENT)
  if(EXISTS "$ENV{DESTDIR}${CMAKE_INSTALL_PREFIX}/lib/cmake/DeepScanRecover/DeepScanRecoverTargets.cmake")
    file(DIFFERENT EXPORT_FILE_CHANGED FILES
         "$ENV{DESTDIR}${CMAKE_INSTALL_PREFIX}/lib/cmake/DeepScanRecover/DeepScanRecoverTargets.cmake"
         "D:/Agy_Deepscan/DeepScanRecover/build-vs2019/_deps/libjpeg-turbo-build/CMakeFiles/Export/lib/cmake/DeepScanRecover/DeepScanRecoverTargets.cmake")
    if(EXPORT_FILE_CHANGED)
      file(GLOB OLD_CONFIG_FILES "$ENV{DESTDIR}${CMAKE_INSTALL_PREFIX}/lib/cmake/DeepScanRecover/DeepScanRecoverTargets-*.cmake")
      if(OLD_CONFIG_FILES)
        message(STATUS "Old export file \"$ENV{DESTDIR}${CMAKE_INSTALL_PREFIX}/lib/cmake/DeepScanRecover/DeepScanRecoverTargets.cmake\" will be replaced.  Removing files [${OLD_CONFIG_FILES}].")
        file(REMOVE ${OLD_CONFIG_FILES})
      endif()
    endif()
  endif()
  file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/lib/cmake/DeepScanRecover" TYPE FILE FILES "D:/Agy_Deepscan/DeepScanRecover/build-vs2019/_deps/libjpeg-turbo-build/CMakeFiles/Export/lib/cmake/DeepScanRecover/DeepScanRecoverTargets.cmake")
  if("${CMAKE_INSTALL_CONFIG_NAME}" MATCHES "^([Dd][Ee][Bb][Uu][Gg])$")
    file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/lib/cmake/DeepScanRecover" TYPE FILE FILES "D:/Agy_Deepscan/DeepScanRecover/build-vs2019/_deps/libjpeg-turbo-build/CMakeFiles/Export/lib/cmake/DeepScanRecover/DeepScanRecoverTargets-debug.cmake")
  endif()
  if("${CMAKE_INSTALL_CONFIG_NAME}" MATCHES "^([Mm][Ii][Nn][Ss][Ii][Zz][Ee][Rr][Ee][Ll])$")
    file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/lib/cmake/DeepScanRecover" TYPE FILE FILES "D:/Agy_Deepscan/DeepScanRecover/build-vs2019/_deps/libjpeg-turbo-build/CMakeFiles/Export/lib/cmake/DeepScanRecover/DeepScanRecoverTargets-minsizerel.cmake")
  endif()
  if("${CMAKE_INSTALL_CONFIG_NAME}" MATCHES "^([Rr][Ee][Ll][Ww][Ii][Tt][Hh][Dd][Ee][Bb][Ii][Nn][Ff][Oo])$")
    file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/lib/cmake/DeepScanRecover" TYPE FILE FILES "D:/Agy_Deepscan/DeepScanRecover/build-vs2019/_deps/libjpeg-turbo-build/CMakeFiles/Export/lib/cmake/DeepScanRecover/DeepScanRecoverTargets-relwithdebinfo.cmake")
  endif()
  if("${CMAKE_INSTALL_CONFIG_NAME}" MATCHES "^([Rr][Ee][Ll][Ee][Aa][Ss][Ee])$")
    file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/lib/cmake/DeepScanRecover" TYPE FILE FILES "D:/Agy_Deepscan/DeepScanRecover/build-vs2019/_deps/libjpeg-turbo-build/CMakeFiles/Export/lib/cmake/DeepScanRecover/DeepScanRecoverTargets-release.cmake")
  endif()
endif()

if("x${CMAKE_INSTALL_COMPONENT}x" STREQUAL "xincludex" OR NOT CMAKE_INSTALL_COMPONENT)
  file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/include" TYPE FILE FILES
    "D:/Agy_Deepscan/DeepScanRecover/build-vs2019/_deps/libjpeg-turbo-build/jconfig.h"
    "D:/Agy_Deepscan/DeepScanRecover/build-vs2019/_deps/libjpeg-turbo-src/jerror.h"
    "D:/Agy_Deepscan/DeepScanRecover/build-vs2019/_deps/libjpeg-turbo-src/jmorecfg.h"
    "D:/Agy_Deepscan/DeepScanRecover/build-vs2019/_deps/libjpeg-turbo-src/jpeglib.h"
    )
endif()

