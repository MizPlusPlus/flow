cmake_minimum_required(VERSION 3.16)

project(flow LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_SUPPRESS_REGENERATION ON)

if(MSVC)
  add_compile_options(/W4 /MP /wd4996)
  set(ENV{QTDIR} "C:/Qt/6.11.1/msvc2022_64")
elseif(XCODE)
  set(CMAKE_XCODE_ATTRIBUTE_DEBUG_INFORMATION_FORMAT "dwarf-with-dsym")
  set(CMAKE_XCODE_ATTRIBUTE_CODE_SIGNING_ALLOWED "NO")
  set(CMAKE_XCODE_ATTRIBUTE_CODE_SIGN_STYLE "Manual")
  set(CMAKE_XCODE_ATTRIBUTE_CODE_SIGN_IDENTITY "")
  set(CMAKE_OSX_DEPLOYMENT_TARGET "13.3")
  set(ENV{QTDIR} "$ENV{HOME}/Qt/6.11.1/macos")
endif()

set(CMAKE_PREFIX_PATH "$ENV{QTDIR}")
find_package(Qt6 REQUIRED COMPONENTS Core Widgets Gui Network Multimedia Qml)
qt_standard_project_setup()

include_directories(
  "flow"
  "flow/ui"
  "LIB_ThirdParty/include"
  "NET_Common/public/src/OSC"
  "libltc/src"
)

set_property(GLOBAL PROPERTY USE_FOLDERS ON)

file(GLOB_RECURSE HEADERS
  "flow/*.h"
  "LIB_ThirdParty/*.h"
  "NET_Common/*.h"
  "libltc/*.h"
)

file(GLOB_RECURSE SOURCES
  "flow/*.cpp"
  "LIB_ThirdParty/*.cpp"
  "NET_Common/*.cpp"
)

if(WIN32)
  set(RESOURCE_FILES
    "flow/flow.rc"
    "flow/rc/qss/global.qss"
    "flow/icon1.ico"
    "flow/qt.conf"
    "flow/qt.qrc"
  )
elseif(APPLE)
  set(RESOURCE_FILES
    "flow/rc/qss/global.qss"
    "flow/qt.conf"
    "flow/qt.qrc"
  )
  file(GLOB BUNDLE_RESOURCE_FILES
    "flow/icon.icns"
  )
  set_source_files_properties(${BUNDLE_RESOURCE_FILES} PROPERTIES MACOSX_PACKAGE_LOCATION Resources)
  source_group("Resources" FILES ${BUNDLE_RESOURCE_FILES})
endif()

source_group(TREE ${CMAKE_CURRENT_SOURCE_DIR} FILES ${HEADERS} ${SOURCES})
source_group("Resource Files" FILES ${RESOURCE_FILES})
qt_add_executable(${PROJECT_NAME} ${SOURCES} ${HEADERS} ${RESOURCE_FILES} ${BUNDLE_RESOURCE_FILES})
set_property(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR} PROPERTY VS_STARTUP_PROJECT ${PROJECT_NAME})

add_subdirectory(libltc)

target_link_libraries(${PROJECT_NAME} PRIVATE Qt6::Core Qt6::Widgets Qt6::Gui Qt6::Network Qt6::Multimedia Qt6::Qml libltc)

if(WIN32)
  target_link_libraries(${PROJECT_NAME} PRIVATE dbghelp)
endif()

set_target_properties(${PROJECT_NAME} PROPERTIES
  WIN32_EXECUTABLE ON
  MACOSX_BUNDLE ON
  MACOSX_BUNDLE_GUI_IDENTIFIER org.etc.${PROJECT_NAME}
  MACOSX_BUNDLE_ICON_FILE "icon.icns"
)

if(WIN32)
  add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND cmd /C \"\"$ENV{QTDIR}\\bin\\windeployqt\" --force --no-translations --no-opengl-sw --no-compiler-runtime \"$<TARGET_FILE:${PROJECT_NAME}>\"\"
  )
elseif(APPLE)
  add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND rm -rf \"$<TARGET_FILE_DIR:${PROJECT_NAME}>/../PlugIns\"
    COMMAND mkdir \"$<TARGET_FILE_DIR:${PROJECT_NAME}>/../PlugIns\"
    COMMAND rm -rf \"$<TARGET_FILE_DIR:${PROJECT_NAME}>/../../../${PROJECT_NAME}.dmg\"    
    COMMAND "$ENV{QTDIR}/bin/macdeployqt" \"$<TARGET_FILE_DIR:${PROJECT_NAME}>/../..\" -dmg
  )
endif()
