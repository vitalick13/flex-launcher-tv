    "${PROJECT_SOURCE_DIR}/scripts/website-icons.py"
# Project info
cmake_minimum_required(VERSION 3.18)
project("Flex Launcher" 
  LANGUAGES C
  VERSION 3.1.1
  DESCRIPTION "Customizable HTPC Application Launcher"
  HOMEPAGE_URL "https://github.com/vitalick13/flex-launcher-tv"
)
set(EXECUTABLE_TITLE "flex-launcher")
set(UXPLAY_STAGE_ROOT "" CACHE PATH "DESTDIR staging root containing the pinned UxPlay binary")
set(UXPLAY_SOURCE_ARCHIVE "" CACHE FILEPATH "Corresponding source archive for bundled UxPlay")
set(BRAND_ICONS_DIR "" CACHE PATH "Directory containing the curated offline SVG brand icon pack")
set(EXECUTABLE_OUTPUT_PATH "${PROJECT_BINARY_DIR}")
include_directories(${PROJECT_BINARY_DIR})

option(EXTRA_WARNINGS "Enable extra compiler warnings" OFF)
if (EXTRA_WARNINGS)
  if (MSVC)
    add_compile_options(/W4 /WX)
  else ()
    add_compile_options(-Wall -Wextra -Wpedantic -Wconversion)
  endif ()
endif ()

# Set Visual Studio solution startup project
if (WIN32)
  set_property(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR} PROPERTY VS_STARTUP_PROJECT ${EXECUTABLE_TITLE})
endif ()

# Minimum library versions for Linux
set(MIN_SDL_VERSION "2.0.14")
set(MIN_SDL_IMAGE_VERSION "2.0.5")
set(MIN_SDL_TTF_VERSION "2.0.15")
set(MIN_GLIBC_VERSION "2.31") # Enforced for .deb packages only

# Generate PKGBUILD script for Arch packages
if (PACKAGE STREQUAL "ARCH")
  configure_file("${PROJECT_SOURCE_DIR}/config/PKGBUILD.in" "${PROJECT_BINARY_DIR}/PKGBUILD")
  return()
endif ()
        
# Import settings
include(${PROJECT_SOURCE_DIR}/config/config_settings.cmake)

# Find dependencies - Linux
if (UNIX)
  find_package(PkgConfig MODULE REQUIRED)
  pkg_check_modules(SDL2 REQUIRED IMPORTED_TARGET sdl2>=${MIN_SDL_VERSION})
  pkg_check_modules(SDL2_IMAGE REQUIRED IMPORTED_TARGET SDL2_image>=${MIN_SDL_IMAGE_VERSION})
  pkg_check_modules(SDL2_TTF REQUIRED IMPORTED_TARGET SDL2_ttf>=${MIN_SDL_TTF_VERSION})
  pkg_check_modules(INIH REQUIRED IMPORTED_TARGET inih)

  # Validate the small Python and shell helpers during configure, not at runtime.
  find_program(PYTHON3_EXECUTABLE python3)
  if (PYTHON3_EXECUTABLE)
    execute_process(
      COMMAND "${PYTHON3_EXECUTABLE}" -c "import pathlib,sys; [compile(pathlib.Path(p).read_text(encoding='utf-8'), p, 'exec') for p in sys.argv[1:]]"
        "${PROJECT_SOURCE_DIR}/scripts/manage-websites.sh"
        "${PROJECT_SOURCE_DIR}/scripts/system-settings.py"
        "${PROJECT_SOURCE_DIR}/scripts/recent-apps.py"
        "${PROJECT_SOURCE_DIR}/scripts/airplay-control.py"
        "${PROJECT_SOURCE_DIR}/scripts/update-manager.py"
        "${PROJECT_SOURCE_DIR}/scripts/website-icons.py"
    DESTINATION "${CMAKE_INSTALL_PREFIX}/share/${EXECUTABLE_TITLE}/scripts"
  )
  install(FILES "${PROJECT_SOURCE_DIR}/config/flex-launcher-autostart.desktop"
    DESTINATION "/etc/xdg/autostart"
  )
  install(DIRECTORY "${PROJECT_SOURCE_DIR}/assets" DESTINATION "${INSTALL_DIR_ASSETS}")
  if (BRAND_ICONS_DIR AND EXISTS "${BRAND_ICONS_DIR}")
    install(DIRECTORY "${BRAND_ICONS_DIR}/" DESTINATION "${INSTALL_DIR_ASSETS}/assets/icons/brands")
  endif ()
  install(DIRECTORY "${PROJECT_SOURCE_DIR}/remote" DESTINATION "${INSTALL_DIR_SHARE}")
endif ()
if (PACKAGE)
  set(CPACK_PACKAGE_NAME ${EXECUTABLE_TITLE})
  set(CPACK_GENERATOR ${PACKAGE})
  include(CPack)
endif ()

#Configure Linux application icons and .desktop file
if (UNIX)
  configure_file("${PROJECT_SOURCE_DIR}/config/launcher.desktop.in" "${PROJECT_BINARY_DIR}/install/${EXECUTABLE_TITLE}.desktop")
  install(FILES "${PROJECT_BINARY_DIR}/install/${EXECUTABLE_TITLE}.desktop" DESTINATION "${INSTALL_DIR_DESKTOP}")
  set(INSTALL_DIR_ICONS "${CMAKE_INSTALL_PREFIX}/share/icons")
  install(FILES "${PROJECT_SOURCE_DIR}/docs/flex-launcher.png" DESTINATION "${INSTALL_DIR_ICONS}/hicolor/48x48/apps")
  install(FILES "${PROJECT_SOURCE_DIR}/docs/flex-launcher.svg" DESTINATION "${INSTALL_DIR_ICONS}/hicolor/scalable/apps")
endif ()
  
# Set paths for config files
set(FONT_PREFIX "${PROJECT_BINARY_DIR}/assets/fonts/")
set(ICONS_PREFIX "${PROJECT_BINARY_DIR}/assets/icons/")
file(COPY "${PROJECT_SOURCE_DIR}/assets" DESTINATION ${PROJECT_BINARY_DIR})

# Generate build config file
if (WIN32)
  string(REPLACE "/" "\\" FONT_PREFIX ${FONT_PREFIX})
  string(REPLACE "/" "\\" ICONS_PREFIX ${ICONS_PREFIX})
endif ()
configure_file("${PROJECT_SOURCE_DIR}/config/config.ini.in" "${PROJECT_BINARY_DIR}/config.ini")

# Generate install config file
if (WIN32)
  set(PATH_ASSETS_RELATIVE "./assets")
  set(FONT_PREFIX "${PATH_ASSETS_RELATIVE}/fonts/")
  set(ICONS_PREFIX "${PATH_ASSETS_RELATIVE}/icons/")
else ()
  set(FONT_PREFIX "${INSTALL_DIR_ASSETS}/assets/fonts/")
  set(ICONS_PREFIX "${INSTALL_DIR_ASSETS}/assets/icons/")
endif ()
  
if (WIN32)
  string(REPLACE "/" "\\" FONT_PREFIX ${FONT_PREFIX})
  string(REPLACE "/" "\\" ICONS_PREFIX ${ICONS_PREFIX})
endif ()
configure_file("${PROJECT_SOURCE_DIR}/config/config.ini.in" "${PROJECT_BINARY_DIR}/install/config.ini")
