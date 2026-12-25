if(MINGW)
  set(CMAKE_RC_FLAGS "${CMAKE_RC_FLAGS} --use-temp-file")
endif()

add_executable(${PROJECT_NAME} WIN32
  ${STUDIO_SOURCES}
  ${STUDIO_SOURCES_DIR}/UI/Platforms/Win32.cpp
  ${STUDIO_SOURCES_DIR}/Libraries/clip_win.cpp
  ${CMAKE_SOURCE_DIR}/../VisualC/HatchStudio/HatchStudio.rc
)

target_compile_definitions(${PROJECT_NAME} PRIVATE
  WIN32 _WINDOWS -DUSE_NATIVE_MENU _CRT_SECURE_NO_WARNINGS SDL_MAIN_HANDLED
  PLATFORM_SETTINGS=<Studio/Settings.h>
)

target_include_directories(${PROJECT_NAME} PRIVATE
  ${STUDIO_SOURCES_DIR}
  ${STUDIO_INCLUDES_DIR}
  ${STUDIO_META_DIR}/win/include/SDL2
)

if(MSVC)
  if(CMAKE_CXX_COMPILER_ARCHITECTURE_ID STREQUAL "X86")
    set(SYSTEM_ARCH "x86")
  elseif(CMAKE_CXX_COMPILER_ARCHITECTURE_ID STREQUAL "x64")
    set(SYSTEM_ARCH "x64")
  else()
    message(FATAL_ERROR "Unsupported architecture: '${CMAKE_SYSTEM_PROCESSOR}'")
  endif()

  target_compile_definitions(${PROJECT_NAME} PRIVATE SDL_MAIN_HANDLED)

  target_link_options(${PROJECT_NAME} PRIVATE "LINKER:/ENTRY:mainCRTStartup")

  target_link_libraries(${PROJECT_NAME}
    ${STUDIO_META_DIR}/win/lib/msvc/${SYSTEM_ARCH}/SDL2.lib
    shlwapi.lib winmm.lib imm32.lib version.lib setupapi.lib
  )
else()
  target_link_libraries(${PROJECT_NAME}
    ${STUDIO_META_DIR}/win/lib/${TOOLCHAIN_PREFIX}/libSDL2main.a
    ${STUDIO_META_DIR}/win/lib/${TOOLCHAIN_PREFIX}/libSDL2.a
    -static -lmingw32 -mwindows -lshlwapi -lwinmm -limm32 -lversion -lhid -lsetupapi
  )
endif()
