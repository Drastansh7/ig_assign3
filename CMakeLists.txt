# macOS + Linux only

cmake_minimum_required(VERSION 3.10)

# folder name becomes project + exe name (dashes stripped)
get_filename_component(ProjectId ${CMAKE_CURRENT_SOURCE_DIR} NAME)
string(REPLACE " " "" ProjectId ${ProjectId})
string(REPLACE "-" "" ProjectId ${ProjectId})

project(${ProjectId})

set(CMAKE_CXX_FLAGS "-std=c++11")

# glut deprecation noise on apple
if(APPLE)
   add_definitions(-Wno-deprecated-declarations)
endif()

find_package(OpenGL REQUIRED)
find_package(GLUT REQUIRED)

if(UNIX AND NOT APPLE)
   find_package(GLEW REQUIRED)
endif()

set(INCLUDE_DIRS ${OPENGL_INCLUDE_DIR} ${GLUT_INCLUDE_DIR})
set(LIBRARIES ${OPENGL_LIBRARIES} ${GLUT_LIBRARIES})

if(UNIX AND NOT APPLE)
   list(APPEND INCLUDE_DIRS ${GLEW_INCLUDE_DIRS})
   list(APPEND LIBRARIES ${GLEW_LIBRARIES})
endif()

include_directories(${INCLUDE_DIRS})

file(GLOB SOURCE_FILES ${CMAKE_CURRENT_SOURCE_DIR}/*.cpp)
file(GLOB INCLUDE_FILES ${CMAKE_CURRENT_SOURCE_DIR}/*.h)

add_executable(${PROJECT_NAME} ${SOURCE_FILES} ${INCLUDE_FILES})

target_link_libraries(${PROJECT_NAME} ${LIBRARIES})

file(COPY ${CMAKE_CURRENT_SOURCE_DIR}/vshader42.glsl
          ${CMAKE_CURRENT_SOURCE_DIR}/fshader42.glsl
          ${CMAKE_CURRENT_SOURCE_DIR}/sphere.8
          ${CMAKE_CURRENT_SOURCE_DIR}/sphere.128.txt
          ${CMAKE_CURRENT_SOURCE_DIR}/sphere.256
          ${CMAKE_CURRENT_SOURCE_DIR}/sphere.1024
     DESTINATION ${CMAKE_BINARY_DIR})
