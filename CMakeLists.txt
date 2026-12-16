cmake_minimum_required(VERSION 3.5)

project(D1GraphicsTool VERSION 1.1.0 LANGUAGES CXX)

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets)

# Older Qt releases link the AGL framework, which is gone from the macOS 26 SDK (Xcode 26), so drop it. Nothing uses it.
if(APPLE AND TARGET WrapOpenGL::WrapOpenGL)
    get_target_property(WRAP_OPENGL_LIBS WrapOpenGL::WrapOpenGL INTERFACE_LINK_LIBRARIES)
    if(WRAP_OPENGL_LIBS)
        list(FILTER WRAP_OPENGL_LIBS EXCLUDE REGEX "(^|[/ ])AGL(\\.framework)?$")
        set_target_properties(WrapOpenGL::WrapOpenGL PROPERTIES INTERFACE_LINK_LIBRARIES "${WRAP_OPENGL_LIBS}")
    endif()
endif()

include_directories(source/)

# MPQ reading and packing. The MPQs of the game only use PKWARE compression, which is built in. zlib and bzip2 are
# always built in too, as DevilutionX reads them and packing mods for it uses them, so they are downloaded where the
# system has none. For offline builds, pass the extracted archives with -DFETCHCONTENT_SOURCE_DIR_MPQFS=<dir>,
# -DFETCHCONTENT_SOURCE_DIR_ZLIB=<dir> and -DFETCHCONTENT_SOURCE_DIR_BZIP2=<dir>.
include(FetchContent)
if(POLICY CMP0135)
    # timestamps of the extracted files from the time of extraction, so changing the URL rebuilds
    cmake_policy(SET CMP0135 NEW)
endif()
FetchContent_Declare(mpqfs
    URL https://github.com/diasurgical/mpqfs/archive/5b28b0a50a96ed05bc470948a0c038fc668d7da1.tar.gz
    URL_HASH SHA256=152475e8058ff1f5e6127f48c6a4d0f4a4a2b77048a3943999614e35a24f3890
)
set(BUILD_TESTING OFF)
find_package(ZLIB QUIET)
find_package(BZip2 QUIET)
if(NOT ZLIB_FOUND)
    FetchContent_Declare(zlib
        URL https://github.com/madler/zlib/releases/download/v1.3.1/zlib-1.3.1.tar.gz
        URL_HASH SHA256=9a93b2b7dfdac77ceba5a558a580e74667dd6fede4585b91eefb60f03b72df23
        # only download it, the library is defined below without zlib's install rules and examples
        SOURCE_SUBDIR no-cmake-project
    )
    FetchContent_MakeAvailable(zlib)
    enable_language(C)
    add_library(ZLIB STATIC
        ${zlib_SOURCE_DIR}/adler32.c
        ${zlib_SOURCE_DIR}/compress.c
        ${zlib_SOURCE_DIR}/crc32.c
        ${zlib_SOURCE_DIR}/deflate.c
        ${zlib_SOURCE_DIR}/infback.c
        ${zlib_SOURCE_DIR}/inffast.c
        ${zlib_SOURCE_DIR}/inflate.c
        ${zlib_SOURCE_DIR}/inftrees.c
        ${zlib_SOURCE_DIR}/trees.c
        ${zlib_SOURCE_DIR}/uncompr.c
        ${zlib_SOURCE_DIR}/zutil.c
    )
    target_include_directories(ZLIB PUBLIC ${zlib_SOURCE_DIR})
    add_library(ZLIB::ZLIB ALIAS ZLIB)
endif()
if(NOT BZIP2_FOUND)
    FetchContent_Declare(bzip2
        URL https://sourceware.org/pub/bzip2/bzip2-1.0.8.tar.gz
        URL_HASH SHA256=ab5a03176ee106d3f0fa90e381da478ddae405918153cca248e682cd0c4a2269
    )
    # the archive has no CMake project, so this only downloads it
    FetchContent_MakeAvailable(bzip2)
    enable_language(C)
    # without stdio, bzip2 expects the application to handle its internal errors
    file(WRITE ${CMAKE_CURRENT_BINARY_DIR}/bz_internal_error.c "#include <stdlib.h>\nvoid bz_internal_error(int errcode) { (void)errcode; abort(); }\n")
    add_library(BZip2 STATIC
        ${bzip2_SOURCE_DIR}/blocksort.c
        ${bzip2_SOURCE_DIR}/bzlib.c
        ${bzip2_SOURCE_DIR}/compress.c
        ${bzip2_SOURCE_DIR}/crctable.c
        ${bzip2_SOURCE_DIR}/decompress.c
        ${bzip2_SOURCE_DIR}/huffman.c
        ${bzip2_SOURCE_DIR}/randtable.c
        ${CMAKE_CURRENT_BINARY_DIR}/bz_internal_error.c
    )
    target_compile_definitions(BZip2 PUBLIC BZ_NO_STDIO)
    target_include_directories(BZip2 PUBLIC ${bzip2_SOURCE_DIR})
    add_library(BZip2::BZip2 ALIAS BZip2)
endif()
set(MPQFS_USE_ZLIB ON)
set(MPQFS_USE_BZIP2 ON)
set(MPQFS_WRITER_EX ON)
FetchContent_MakeAvailable(mpqfs)

set(PROJECT_SOURCES
        source/views/celview.cpp
        source/cli/cli.cpp
        source/convert/convert.cpp
        source/config/config.cpp
        source/d1formats/d1amp.cpp
        source/d1formats/d1cel.cpp
        source/d1formats/d1celframe.cpp
        source/d1formats/d1celtileset.cpp
        source/d1formats/d1celtilesetframe.cpp
        source/d1formats/d1cl2.cpp
        source/d1formats/d1gfx.cpp
        source/d1formats/d1gif.cpp
        source/d1formats/d1image.cpp
        source/d1formats/d1min.cpp
        source/d1formats/d1pcx.cpp
        source/d1formats/d1pcxplugin.cpp
        source/palette/coloradjustment.cpp
        source/palette/d1pal.cpp
        source/palette/d1palhits.cpp
        source/palette/monstertrnvariants.cpp
        source/gamedata/gamedata.cpp
        source/mpq/gamefiles.cpp
        source/mpq/mpqarchive.cpp
        source/mpq/mpqpacker.cpp
        source/d1formats/d1sol.cpp
        source/d1formats/d1specials.cpp
        source/d1formats/d1til.cpp
        source/d1formats/d1trn.cpp
        source/dialogs/batchexportdialog.cpp
        source/dialogs/exportdialog.cpp
        source/dialogs/importdialog.cpp
        source/dialogs/mpqdialog.cpp
        source/dialogs/mpqmanagerdialog.cpp
        source/views/view.cpp
        source/views/levelcelview.cpp
        source/widgets/adjustcolorswidget.cpp
        source/widgets/leveltabframewidget.cpp
        source/widgets/leveltabsubtilewidget.cpp
        source/widgets/leveltabtilewidget.cpp
        source/main.cpp
        source/mainwindow.cpp
        source/dialogs/openasdialog.cpp
        source/widgets/palettewidget.cpp
        source/dialogs/settingsdialog.cpp
        source/undostack/framecmds.cpp
        source/undostack/framecmds.h
        source/undostack/undostack.cpp
        source/undostack/undostack.h
        source/undostack/command.cpp
        source/undostack/command.h
        source/undostack/undomacro.cpp
        source/undostack/undomacro.h
        source/video/smackerconverter.cpp
        source/video/smackerencoder.cpp
        source/video/videopalette.cpp
)

if(APPLE)
    set_source_files_properties(resources/icon.icns PROPERTIES MACOSX_PACKAGE_LOCATION Resources)
    list(APPEND PROJECT_SOURCES resources/icon.icns)
endif()

if(${QT_VERSION_MAJOR} GREATER_EQUAL 6)
    qt_add_executable(D1GraphicsTool
        resources/D1GraphicsTool.rc
        resources/d1files.qrc
        MANUAL_FINALIZATION
        ${PROJECT_SOURCES}
    )
else()
    add_executable(D1GraphicsTool
        resources/D1GraphicsTool.rc
        resources/d1files.qrc
        ${PROJECT_SOURCES}
    )
endif()

target_link_libraries(D1GraphicsTool PRIVATE Qt${QT_VERSION_MAJOR}::Widgets mpqfs::mpqfs)

if(MSVC)
    # Qt 5.15 and older Qt 6 use stdext::make_checked_array_iterator, removed in VS 2026's STL
    target_compile_options(D1GraphicsTool PRIVATE "/FI${PROJECT_SOURCE_DIR}/source/compat/msvc_stdext.h")
endif()

set_target_properties(D1GraphicsTool PROPERTIES
    MACOSX_BUNDLE_GUI_IDENTIFIER d1-graphics-tool.savagesteel.net
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
    MACOSX_BUNDLE_BUNDLE_NAME "D1GraphicsTool"
    MACOSX_BUNDLE_ICON_FILE icon.icns
    MACOSX_BUNDLE TRUE
    WIN32_EXECUTABLE TRUE
)

include(GNUInstallDirs)

install(TARGETS D1GraphicsTool
    BUNDLE DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})

if(QT_VERSION_MAJOR EQUAL 6)
    qt_finalize_executable(D1GraphicsTool)
endif()

set(CPACK_PACKAGE_VENDOR "diasurgical")
set(CPACK_PACKAGE_CONTACT "Anders Jenbo <anders@jenbo.dk>")
set(CPACK_PACKAGE_HOMEPAGE_URL "https://github.com/diasurgical/d1-modding-kit")
set(CPACK_PACKAGE_DESCRIPTION "Diablo 1 Graphics Tool can open CEL/CL2 graphics files and display them with chosen color palette (PAL) and color translation (TRN) files.")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Work with Diablo 1 graphics files")
set(CPACK_PACKAGE_VERSION_MAJOR ${PROJECT_VERSION_MAJOR})
set(CPACK_PACKAGE_VERSION_MINOR ${PROJECT_VERSION_MINOR})
set(CPACK_PACKAGE_VERSION_PATCH ${PROJECT_VERSION_PATCH})
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
  set(CPACK_STRIP_FILES TRUE)

  install(FILES "${PROJECT_SOURCE_DIR}/debian/usr/share/applications/${PROJECT_NAME}.desktop"
    DESTINATION "${CMAKE_INSTALL_DATADIR}/applications"
  )

  install(FILES "${PROJECT_SOURCE_DIR}/resources/icon.svg"
    DESTINATION "${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps"
    RENAME "d1graphicstool.svg"
  )

  # -G DEB
  string(TOLOWER ${PROJECT_NAME} project_name)
  set(CPACK_PACKAGE_NAME ${project_name})
  set(CPACK_DEBIAN_PACKAGE_SECTION "graphics")

  if(${QT_VERSION_MAJOR} GREATER_EQUAL 6)
    set(CPACK_DEBIAN_PACKAGE_DEPENDS "libqt6widgets6 (>= 6.2.4), qt6-qpa-plugins (>= 6.2.4)")
  else()
    set(CPACK_DEBIAN_PACKAGE_DEPENDS "libqt5widgets5 (>= 5.15.0)")
  endif()
  set(CPACK_DEBIAN_FILE_NAME DEB-DEFAULT)

  find_program(DPKG dpkg)
  if(DPKG)
    list(APPEND CPACK_GENERATOR "DEB")
  endif()
elseif(WIN32)
  # Bundle the Qt runtime next to the executable when installing
  get_target_property(qmake_executable Qt${QT_VERSION_MAJOR}::qmake IMPORTED_LOCATION)
  get_filename_component(qt_bin_dir "${qmake_executable}" DIRECTORY)
  find_program(WINDEPLOYQT_EXECUTABLE windeployqt HINTS "${qt_bin_dir}" REQUIRED)
  # Qt 6's windeployqt no longer has this option.
  set(windeployqt_extra_flags "")
  if(QT_VERSION_MAJOR LESS 6)
    set(windeployqt_extra_flags "--no-virtualkeyboard")
  endif()
  install(CODE "
    execute_process(
      COMMAND \"${WINDEPLOYQT_EXECUTABLE}\"
        --no-compiler-runtime --no-opengl-sw --no-system-d3d-compiler
        ${windeployqt_extra_flags} --no-translations --no-quick-import
        \"\$ENV{DESTDIR}\${CMAKE_INSTALL_PREFIX}/${CMAKE_INSTALL_BINDIR}/D1GraphicsTool.exe\"
      COMMAND_ERROR_IS_FATAL ANY
    )
  ")

  # Ship the MSVC runtime as app-local DLLs
  set(CMAKE_INSTALL_SYSTEM_RUNTIME_DESTINATION ${CMAKE_INSTALL_BINDIR})
  include(InstallRequiredSystemLibraries)

  # -G WIX
  set(CPACK_PACKAGE_NAME "Diablo 1 Graphics Tool")
  set(CPACK_PACKAGE_INSTALL_DIRECTORY "D1GraphicsTool")
  set(CPACK_PACKAGE_EXECUTABLES "D1GraphicsTool;Diablo 1 Graphics Tool")
  if(CMAKE_SIZEOF_VOID_P EQUAL 8)
    set(CPACK_PACKAGE_FILE_NAME "D1GraphicsTool-${PROJECT_VERSION}-Windows-x64")
  else()
    set(CPACK_PACKAGE_FILE_NAME "D1GraphicsTool-${PROJECT_VERSION}-Windows-x86")
  endif()
  # WiX wants .txt or .rtf
  configure_file("${PROJECT_SOURCE_DIR}/LICENSE.md" "${CMAKE_BINARY_DIR}/LICENSE.txt" COPYONLY)
  set(CPACK_RESOURCE_FILE_LICENSE "${CMAKE_BINARY_DIR}/LICENSE.txt")
  set(CPACK_WIX_VERSION 4)
  # Never change this, it is how Windows recognises newer versions as upgrades
  set(CPACK_WIX_UPGRADE_GUID "C07AB7E1-DF5E-45F6-AD38-C15F1A81752D")
  set(CPACK_WIX_PRODUCT_ICON "${PROJECT_SOURCE_DIR}/resources/icon.ico")
  set(CPACK_WIX_PROGRAM_MENU_FOLDER ".")
  set(CPACK_GENERATOR "WIX")
elseif(APPLE)
  # Bundle the Qt frameworks and plugins into the .app when installing
  get_target_property(qmake_executable Qt${QT_VERSION_MAJOR}::qmake IMPORTED_LOCATION)
  get_filename_component(qt_bin_dir "${qmake_executable}" DIRECTORY)
  find_program(MACDEPLOYQT_EXECUTABLE macdeployqt HINTS "${qt_bin_dir}" REQUIRED)
  install(CODE "
    set(app \"\$ENV{DESTDIR}\${CMAKE_INSTALL_PREFIX}/D1GraphicsTool.app\")
    execute_process(
      COMMAND \"${MACDEPLOYQT_EXECUTABLE}\" \"\${app}\" -always-overwrite
      COMMAND_ERROR_IS_FATAL ANY
    )
    # macdeployqt rewrites the binaries, which breaks their signatures, and
    # Apple Silicon refuses to run unsigned code, so sign it again (ad hoc)
    execute_process(
      COMMAND codesign --force --deep --sign - \"\${app}\"
      COMMAND_ERROR_IS_FATAL ANY
    )
  ")

  # -G DragNDrop
  set(CPACK_PACKAGE_FILE_NAME "D1GraphicsTool-${PROJECT_VERSION}-macOS")
  set(CPACK_DMG_VOLUME_NAME "D1GraphicsTool")
  set(CPACK_GENERATOR "DragNDrop")
endif()

include(CPack)
