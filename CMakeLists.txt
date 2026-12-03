cmake_minimum_required(VERSION 3.16)
project(trabalho2 LANGUAGES CXX)

# Localiza cabeçalhos e opções de ligação do servidor HTTP
find_package(PkgConfig REQUIRED)
pkg_check_modules(Libevent REQUIRED IMPORTED_TARGET libevent)

# Configura o compilador para C++17
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Compila todos os módulos em um único executável
add_executable(T-Rex.x
    src/main.cpp
    src/model_loader.cpp
    src/object.cpp
    src/game_motion.cpp
    src/game_scene.cpp
    src/scene_renderer.cpp
    src/web_server.cpp
    lib/camera/camera.cpp
    lib/color/ambient.cpp
    lib/color/color.cpp
    lib/color/diffuse.cpp
    lib/color/mesh_lighting.cpp
    lib/color/specular.cpp
    lib/cut/cut.cpp
    lib/fillpoly/fillpoly.cpp
    lib/pipeline/pipeline.cpp
    lib/transformations/transformations.cpp
    lib/winged_edge/winged_edge.cpp
)
# Expõe os cabeçalhos do projeto ao alvo e liga o executável ao Libevent
target_include_directories(T-Rex.x PRIVATE include lib)
target_link_libraries(T-Rex.x PRIVATE PkgConfig::Libevent)

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(T-Rex.x PRIVATE -Wall -Wextra -Wpedantic)
endif()
