# Install script for directory: /home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/apps/sample/temp

# Set the install prefix
if(NOT DEFINED CMAKE_INSTALL_PREFIX)
  set(CMAKE_INSTALL_PREFIX "/usr/local")
endif()
string(REGEX REPLACE "/$" "" CMAKE_INSTALL_PREFIX "${CMAKE_INSTALL_PREFIX}")

# Set the install configuration name.
if(NOT DEFINED CMAKE_INSTALL_CONFIG_NAME)
  if(BUILD_TYPE)
    string(REGEX REPLACE "^[^A-Za-z0-9_]+" ""
           CMAKE_INSTALL_CONFIG_NAME "${BUILD_TYPE}")
  else()
    set(CMAKE_INSTALL_CONFIG_NAME "")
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

# Install shared libraries without execute permission?
if(NOT DEFINED CMAKE_INSTALL_SO_NO_EXE)
  set(CMAKE_INSTALL_SO_NO_EXE "1")
endif()

# Is this installation the result of a crosscompile?
if(NOT DEFINED CMAKE_CROSSCOMPILING)
  set(CMAKE_CROSSCOMPILING "FALSE")
endif()

# Set default install directory permissions.
if(NOT DEFINED CMAKE_OBJDUMP)
  set(CMAKE_OBJDUMP "/home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/prebuilts/host/gcc/gcc-ts-10.3-2023.10-x86_64-arm-none-linux-uclibcgnueabihf/bin/arm-ts-linux-uclibcgnueabihf-objdump")
endif()

if(NOT CMAKE_INSTALL_LOCAL_ONLY)
  # Include the install script for each subdirectory.
  include("/home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/apps/sample/temp/loop/cmake_install.cmake")
  include("/home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/apps/sample/temp/vpss_stitch/cmake_install.cmake")
  include("/home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/apps/sample/temp/region/cmake_install.cmake")
  include("/home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/apps/sample/temp/venc/cmake_install.cmake")
  include("/home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/apps/sample/temp/aov/cmake_install.cmake")
  include("/home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/apps/sample/temp/aov+/cmake_install.cmake")
  include("/home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/apps/sample/temp/audio/cmake_install.cmake")
  include("/home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/apps/sample/temp/trp/cve/cmake_install.cmake")
  include("/home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/apps/sample/temp/tsalg/cmake_install.cmake")
  include("/home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/apps/sample/temp/tsalg_video/cmake_install.cmake")
  include("/home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/apps/sample/temp/cpm/cmake_install.cmake")
  include("/home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/apps/sample/temp/drv/efuse/cmake_install.cmake")
  include("/home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/apps/sample/temp/drv/wdt/cmake_install.cmake")
  include("/home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/apps/sample/temp/drv/lcd_spi/cmake_install.cmake")
  include("/home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/apps/sample/temp/zoom/cmake_install.cmake")
  include("/home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/apps/sample/temp/vpss/cmake_install.cmake")
  include("/home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/apps/sample/temp/vgs/cmake_install.cmake")
  include("/home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/apps/sample/temp/vi/cmake_install.cmake")
  include("/home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/apps/sample/temp/fastboot/cmake_install.cmake")
  include("/home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/apps/sample/temp/tsalg_multithreads/cmake_install.cmake")
  include("/home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/apps/sample/temp/mvd/cmake_install.cmake")
  include("/home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/apps/sample/temp/loop_pcpp/cmake_install.cmake")
  include("/home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/apps/sample/temp/av_loop/cmake_install.cmake")

endif()

if(CMAKE_INSTALL_COMPONENT)
  set(CMAKE_INSTALL_MANIFEST "install_manifest_${CMAKE_INSTALL_COMPONENT}.txt")
else()
  set(CMAKE_INSTALL_MANIFEST "install_manifest.txt")
endif()

string(REPLACE ";" "\n" CMAKE_INSTALL_MANIFEST_CONTENT
       "${CMAKE_INSTALL_MANIFEST_FILES}")
file(WRITE "/home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/apps/sample/temp/${CMAKE_INSTALL_MANIFEST}"
     "${CMAKE_INSTALL_MANIFEST_CONTENT}")
