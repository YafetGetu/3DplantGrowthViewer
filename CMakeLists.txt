cmake_minimum_required(VERSION 3.20)
project(FlowerSimulator LANGUAGES CXX C)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(OpenGL REQUIRED)
find_package(FreeGLUT CONFIG QUIET)

if(NOT FreeGLUT_FOUND)
    include(FetchContent)
    set(FREEGLUT_BUILD_DEMOS OFF CACHE BOOL "" FORCE)
    set(FREEGLUT_BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
    set(FREEGLUT_BUILD_STATIC_LIBS ON CACHE BOOL "" FORCE)
    FetchContent_Declare(
        freeglut
        URL https://github.com/FreeGLUTProject/freeglut/releases/download/v3.6.0/freeglut-3.6.0.tar.gz
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE
    )
    set(CMAKE_POLICY_VERSION_MINIMUM 3.5)
    FetchContent_MakeAvailable(freeglut)
endif()

set(CORE_SOURCES
    FlowerSimulator/Flowers/Flower.cpp
    FlowerSimulator/Flowers/Rose.cpp
    FlowerSimulator/Flowers/Sunflower.cpp
    FlowerSimulator/Flowers/Tulip.cpp
    FlowerSimulator/Flowers/Daisy.cpp
    FlowerSimulator/Flowers/Lavender.cpp
    FlowerSimulator/Flowers/Lily.cpp
    FlowerSimulator/Garden/Garden.cpp
    FlowerSimulator/Garden/Soil.cpp
    FlowerSimulator/Garden/Decorations.cpp
    FlowerSimulator/Graphics/Camera.cpp
    FlowerSimulator/Graphics/Lighting.cpp
    FlowerSimulator/Graphics/Animation.cpp
)

add_executable(FlowerSimulator
    FlowerSimulator/main.cpp
    FlowerSimulator/Interface/UI.cpp
    ${CORE_SOURCES}
)

if(TARGET FreeGLUT::freeglut)
    target_link_libraries(FlowerSimulator PRIVATE
        OpenGL::GL
        OpenGL::GLU
        FreeGLUT::freeglut
    )
elseif(TARGET freeglut_static)
    target_compile_definitions(FlowerSimulator PRIVATE FREEGLUT_STATIC)
    target_include_directories(FlowerSimulator PRIVATE ${freeglut_SOURCE_DIR}/include)
    target_link_libraries(FlowerSimulator PRIVATE
        OpenGL::GL
        OpenGL::GLU
        freeglut_static
    )
else()
    target_include_directories(FlowerSimulator PRIVATE ${freeglut_SOURCE_DIR}/include)
    target_link_libraries(FlowerSimulator PRIVATE
        OpenGL::GL
        OpenGL::GLU
        freeglut
    )
endif()

enable_testing()
add_executable(FlowerSimulatorTests
    tests/FlowerSimulatorTests.cpp
    ${CORE_SOURCES}
)

target_link_libraries(FlowerSimulatorTests PRIVATE
    OpenGL::GL
    OpenGL::GLU
)

add_test(NAME FlowerSimulatorUnitTests COMMAND FlowerSimulatorTests)
