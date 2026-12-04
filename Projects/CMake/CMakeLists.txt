cmake_minimum_required(VERSION 3.10)

# set the project name and version
project(HatchStudio VERSION 1.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED True)

set(SOURCES_DIR "${CMAKE_SOURCE_DIR}/../../Source")
set(INCLUDES_DIR "${CMAKE_SOURCE_DIR}/../../Include")

add_executable(${PROJECT_NAME})

target_include_directories(${PROJECT_NAME} PUBLIC
  ${SOURCES_DIR}
  ${INCLUDES_DIR}
)

set(CMAKE_CXX_FLAGS "-Wno-changes-meaning")

target_sources(${PROJECT_NAME} PUBLIC
  ${SOURCES_DIR}/UI/Platforms/Common.cpp
  ${INCLUDES_DIR}/Libraries/miniz.c
  ${SOURCES_DIR}/Libraries/clip.cpp
  ${SOURCES_DIR}/Libraries/image.cpp
  ${SOURCES_DIR}/Libraries/tinyfiledialogs.c
  ${SOURCES_DIR}/Studio/Editors/ResourceEditor.cpp
  ${SOURCES_DIR}/Studio/Editors/SceneEditor.cpp
  ${SOURCES_DIR}/Studio/Editors/TileCollisionEditor.cpp
  ${SOURCES_DIR}/Studio/Subcontrols/TileCollisionEditorPanel.cpp
  ${SOURCES_DIR}/Studio/Subcontrols/TileDrawingWidget.cpp
  ${SOURCES_DIR}/Studio/Subcontrols/TileSelector.cpp
  ${SOURCES_DIR}/Studio/Hashing/MD5.cpp
  ${SOURCES_DIR}/Studio/Hashing/Murmur.cpp
  ${SOURCES_DIR}/Studio/ImageFormats/GIF.cpp
  ${SOURCES_DIR}/Studio/Impl.cpp
  ${SOURCES_DIR}/Studio/StageTileset.cpp
  ${SOURCES_DIR}/Studio/IO/FileStream.cpp
  ${SOURCES_DIR}/Studio/IO/MemoryStream.cpp
  ${SOURCES_DIR}/Studio/IO/ResourceStream.cpp
  ${SOURCES_DIR}/Studio/IO/Stream.cpp
  ${SOURCES_DIR}/Studio/Memory.cpp
  ${SOURCES_DIR}/UI/Controls/Button.cpp
  ${SOURCES_DIR}/UI/Controls/ComboBox.cpp
  ${SOURCES_DIR}/UI/Controls/Container.cpp
  ${SOURCES_DIR}/UI/Controls/Control.cpp
  ${SOURCES_DIR}/UI/Controls/DialogBox.cpp
  ${SOURCES_DIR}/UI/Controls/DropDown.cpp
  ${SOURCES_DIR}/UI/Controls/Form.cpp
  ${SOURCES_DIR}/UI/Controls/Label.cpp
  ${SOURCES_DIR}/UI/Controls/ListView.cpp
  ${SOURCES_DIR}/UI/Controls/MenuBar.cpp
  ${SOURCES_DIR}/UI/Controls/NumericUpDownBox.cpp
  ${SOURCES_DIR}/UI/Controls/PropertyGrid.cpp
  ${SOURCES_DIR}/UI/Controls/RadialKnob.cpp
  ${SOURCES_DIR}/UI/Controls/ScrollBar.cpp
  ${SOURCES_DIR}/UI/Controls/ShowHideTabControl.cpp
  ${SOURCES_DIR}/UI/Controls/SplitContainer.cpp
  ${SOURCES_DIR}/UI/Controls/TabControls.cpp
  ${SOURCES_DIR}/UI/Controls/Textbox.cpp
  ${SOURCES_DIR}/UI/Controls/ToolStrip.cpp
  ${SOURCES_DIR}/UI/Controls/ToolTip.cpp
  ${SOURCES_DIR}/UI/Filesystem/Paths.cpp
  ${SOURCES_DIR}/UI/Graphics/Font.cpp
  ${SOURCES_DIR}/UI/Graphics/Renderer.cpp
  ${SOURCES_DIR}/UI/System/Application.cpp
  ${SOURCES_DIR}/UI/System/Clipboard.cpp
  ${SOURCES_DIR}/UI/System/Diagnostics.cpp
  ${SOURCES_DIR}/UI/System/Menu.cpp
  ${SOURCES_DIR}/UI/System/SystemDialog.cpp
  ${SOURCES_DIR}/Math.cpp
  ${SOURCES_DIR}/Resources.cpp
  ${SOURCES_DIR}/Strings.cpp
  ${SOURCES_DIR}/Main.cpp
  ${INCLUDES_DIR}/Libraries/miniz.h
  ${INCLUDES_DIR}/Libraries/stb_truetype.h
  ${SOURCES_DIR}/Libraries/stb_image.h
  ${SOURCES_DIR}/Libraries/stb_image_write.h
  ${SOURCES_DIR}/Libraries/tinyfiledialogs.h
  ${SOURCES_DIR}/Studio/Editors/ResourceEditor.hpp
  ${SOURCES_DIR}/Studio/Editors/SceneEditor.hpp
  ${SOURCES_DIR}/Studio/Editors/TileCollisionEditor.hpp
  ${SOURCES_DIR}/Studio/Subcontrols/TileCollisionEditorPanel.hpp
  ${SOURCES_DIR}/Studio/Subcontrols/TileDrawingWidget.hpp
  ${SOURCES_DIR}/Studio/Subcontrols/TileSelector.hpp
  ${SOURCES_DIR}/Studio/Impl.hpp
  ${SOURCES_DIR}/Studio/StageTileset.hpp
  ${SOURCES_DIR}/UI/Components/Collections.hpp
  ${SOURCES_DIR}/UI/Controls/Button.hpp
  ${SOURCES_DIR}/UI/Controls/ComboBox.hpp
  ${SOURCES_DIR}/UI/Controls/Container.hpp
  ${SOURCES_DIR}/UI/Controls/Control.hpp
  ${SOURCES_DIR}/UI/Controls/DialogBox.hpp
  ${SOURCES_DIR}/UI/Controls/DropDown.hpp
  ${SOURCES_DIR}/UI/Controls/Form.hpp
  ${SOURCES_DIR}/UI/Controls/Label.hpp
  ${SOURCES_DIR}/UI/Controls/ListView.hpp
  ${SOURCES_DIR}/UI/Controls/NumericUpDownBox.hpp
  ${SOURCES_DIR}/UI/Controls/PropertyGrid.hpp
  ${SOURCES_DIR}/UI/Controls/RadialKnob.hpp
  ${SOURCES_DIR}/UI/Controls/ScrollBar.hpp
  ${SOURCES_DIR}/UI/Controls/ShowHideTabControl.hpp
  ${SOURCES_DIR}/UI/Controls/SplitContainer.hpp
  ${SOURCES_DIR}/UI/Controls/TabControls.hpp
  ${SOURCES_DIR}/UI/Controls/Textbox.hpp
  ${SOURCES_DIR}/UI/Controls/ToolStrip.hpp
  ${SOURCES_DIR}/UI/Controls/ToolTip.hpp
  ${SOURCES_DIR}/UI/Filesystem/Paths.hpp
  ${SOURCES_DIR}/UI/Graphics/Font.hpp
  ${SOURCES_DIR}/UI/Graphics/Renderer.hpp
  ${SOURCES_DIR}/UI/System/Application.hpp
  ${SOURCES_DIR}/UI/System/Clipboard.hpp
  ${SOURCES_DIR}/UI/System/Diagnostics.hpp
  ${SOURCES_DIR}/UI/System/Menu.hpp
  ${SOURCES_DIR}/UI/System/SystemDialog.hpp
)

target_compile_definitions(${PROJECT_NAME} PUBLIC
  PLATFORM_SETTINGS=<Studio/Settings.h>
)

if(${CMAKE_SYSTEM_NAME} MATCHES "Windows")
  target_compile_definitions(${PROJECT_NAME} PUBLIC
    WIN32 _WINDOWS -DUSE_NATIVE_MENU
  )

  target_include_directories(${PROJECT_NAME} PUBLIC
    win/include
    win/include/SDL2
  )

  target_sources(${PROJECT_NAME} PUBLIC
    ${SOURCES_DIR}/UI/Platforms/Win32.cpp
    ${SOURCES_DIR}/Libraries/clip_win.cpp)

  target_link_libraries(${PROJECT_NAME}
    ${CMAKE_SOURCE_DIR}/win/lib/${TOOLCHAIN_PREFIX}/libSDL2.dll.a
    ${CMAKE_SOURCE_DIR}/win/lib/${TOOLCHAIN_PREFIX}/libSDL2main.a
    -static -lmingw32 -mwindows -lshlwapi -lwindowscodecs
  )
else()
  target_sources(${PROJECT_NAME} PUBLIC
    ${SOURCES_DIR}/UI/Platforms/Linux.cpp
    ${SOURCES_DIR}/Libraries/clip_none.cpp)

  find_package(SDL2 REQUIRED)
  target_link_libraries(${PROJECT_NAME} ${SDL2_LIBRARIES})
endif()

add_definitions(-DSDL_MAIN_HANDLED)
