add_executable(${PROJECT_NAME}
  ${STUDIO_SOURCES}
  ${STUDIO_SOURCES_DIR}/UI/Platforms/Linux.cpp
  ${STUDIO_SOURCES_DIR}/Libraries/clip_none.cpp)

target_include_directories(${PROJECT_NAME} PRIVATE
  ${STUDIO_SOURCES_DIR}
  ${STUDIO_INCLUDES_DIR}
)

target_compile_definitions(${PROJECT_NAME} PRIVATE
  PLATFORM_SETTINGS=<Studio/Settings.h>
)

set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wno-changes-meaning")

find_package(SDL2 REQUIRED)
target_link_libraries(${PROJECT_NAME} ${SDL2_LIBRARIES})
