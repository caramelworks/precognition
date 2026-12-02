cmake_minimum_required(VERSION 3.24)
project(caramel_precognition VERSION 0.1.0 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Caramel CONFIG REQUIRED)

# Header-only library
add_library(caramel_precognition INTERFACE)
target_include_directories(caramel_precognition INTERFACE
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:include>
)
target_link_libraries(caramel_precognition INTERFACE Caramel::caramel)
add_library(Caramel::precognition ALIAS caramel_precognition)

# Tests
include(CTest)
if(BUILD_TESTING)
  enable_testing()
  add_executable(precognition_unit tests/precognition.cpp)
  target_link_libraries(precognition_unit PRIVATE caramel_precognition)
  target_compile_options(precognition_unit PRIVATE -Wall -Wextra)
  add_test(NAME precognition_unit COMMAND precognition_unit)
endif()

# Install
install(TARGETS caramel_precognition EXPORT CaramelPrecognitionTargets)
install(DIRECTORY include/ DESTINATION include)
install(EXPORT CaramelPrecognitionTargets
  NAMESPACE Caramel::
  DESTINATION lib/cmake/CaramelPrecognition)
