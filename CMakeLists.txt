cmake_minimum_required(VERSION 3.28)
project(luciernagas CXX)

# Motor local con AE_ENGINE_DIR o fijo con AE_ENGINE_GIT_TAG.
set(AE_ENGINE_DIR "" CACHE PATH "AwesomeEngine checkout consumed by this project")
set(AE_ENGINE_GIT_REPOSITORY "" CACHE STRING "AwesomeEngine repository fetched with FetchContent")
set(AE_ENGINE_GIT_TAG "" CACHE STRING "Fixed AwesomeEngine tag or commit (never a moving branch)")

if(AE_ENGINE_DIR)
  if(NOT EXISTS "${AE_ENGINE_DIR}/cmake/AwesomeEngineProject.cmake")
    message(FATAL_ERROR "AE_ENGINE_DIR='${AE_ENGINE_DIR}' is not an AwesomeEngine checkout (cmake/AwesomeEngineProject.cmake is missing)")
  endif()
  add_subdirectory("${AE_ENGINE_DIR}" "${CMAKE_BINARY_DIR}/AwesomeEngine")
elseif(AE_ENGINE_GIT_REPOSITORY AND AE_ENGINE_GIT_TAG)
  if(AE_ENGINE_GIT_TAG MATCHES "^(main|master|develop|HEAD)$")
    message(FATAL_ERROR "AE_ENGINE_GIT_TAG must be a fixed tag or commit, not the moving branch '${AE_ENGINE_GIT_TAG}'")
  endif()
  include(FetchContent)
  FetchContent_Declare(awesome_engine GIT_REPOSITORY "${AE_ENGINE_GIT_REPOSITORY}" GIT_TAG "${AE_ENGINE_GIT_TAG}")
  FetchContent_MakeAvailable(awesome_engine)
else()
  message(FATAL_ERROR "AwesomeEngine was not found. Pass -DAE_ENGINE_DIR=<engine checkout> for local development, "
                      "or -DAE_ENGINE_GIT_REPOSITORY=<url> -DAE_ENGINE_GIT_TAG=<fixed tag or commit>. "
                      "The installed package mode (find_package) is not published yet.")
endif()

# Ejecutable con el menú del motor y las escenas propias.
ae_add_project(luciernagas)

# Programa que dibuja el arte y con --check lo comprueba.
add_executable(luciernagas_art Tools/Art/DrawArt.cpp)
target_link_libraries(luciernagas_art PRIVATE SFML::Graphics)
target_compile_features(luciernagas_art PRIVATE cxx_std_20)
if(MSVC)
  target_compile_options(luciernagas_art PRIVATE /W4 /utf-8)
else()
  target_compile_options(luciernagas_art PRIVATE -Wall -Wextra)
endif()

# Pruebas sin ventana de niveles, prefabs, recorridos y arte.
include(CTest)
if(BUILD_TESTING)
  ae_add_project_test(luciernagas.levels PROJECT luciernagas SOURCES Tests/LevelsTests.cpp LABELS "luciernagas;headless")
  add_test(NAME luciernagas.art COMMAND luciernagas_art --check --root "${CMAKE_CURRENT_SOURCE_DIR}")
  set_tests_properties(luciernagas.art PROPERTIES LABELS "luciernagas;headless")
endif()
