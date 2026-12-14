cmake_minimum_required(VERSION 3.15)
project(CrucibleFEA VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Homebrew libomp path on Apple Silicon
if(APPLE)
  set(OpenMP_ROOT "/opt/homebrew/opt/libomp")
endif()

find_package(OpenMP REQUIRED)

# ------------------------------------------------------------------
# Common include directory
# ------------------------------------------------------------------
set(FEA_HEADERS
  src/fea_types.hpp
  src/elements.hpp
  src/elements_3d.hpp
  src/locking_mitigation.hpp
  src/sparse.hpp
  src/preconditioners.hpp
  src/solver.hpp
  src/mesh.hpp
  src/postprocess.hpp
  src/convergence.hpp
  src/adaptivity.hpp
  src/thermal.hpp
  src/dynamics.hpp
  src/nonlinear.hpp
  src/contact.hpp
  src/fea.hpp
)

# ------------------------------------------------------------------
# Validation case executables
# ------------------------------------------------------------------
add_executable(FEA_Cantilever src/main_cantilever.cpp ${FEA_HEADERS})
target_include_directories(FEA_Cantilever PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(FEA_Cantilever PRIVATE OpenMP::OpenMP_CXX)

add_executable(FEA_Michell src/main_michell.cpp ${FEA_HEADERS})
target_include_directories(FEA_Michell PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(FEA_Michell PRIVATE OpenMP::OpenMP_CXX)

add_executable(FEA_Cook src/main_cook.cpp ${FEA_HEADERS})
target_include_directories(FEA_Cook PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(FEA_Cook PRIVATE OpenMP::OpenMP_CXX)

add_executable(FEA_LBracket src/main_lbracket.cpp ${FEA_HEADERS})
target_include_directories(FEA_LBracket PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(FEA_LBracket PRIVATE OpenMP::OpenMP_CXX)

add_executable(FEA_Patch src/main_patch.cpp ${FEA_HEADERS})
target_include_directories(FEA_Patch PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(FEA_Patch PRIVATE OpenMP::OpenMP_CXX)

add_executable(FEA_PlateHole src/main_plate_hole.cpp ${FEA_HEADERS})
target_include_directories(FEA_PlateHole PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(FEA_PlateHole PRIVATE OpenMP::OpenMP_CXX)

add_executable(FEA_AdaptHole src/main_adapt_hole.cpp ${FEA_HEADERS})
target_include_directories(FEA_AdaptHole PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(FEA_AdaptHole PRIVATE OpenMP::OpenMP_CXX)

add_executable(FEA_ThermalCylinder src/main_thermal.cpp ${FEA_HEADERS})
target_include_directories(FEA_ThermalCylinder PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(FEA_ThermalCylinder PRIVATE OpenMP::OpenMP_CXX)

add_executable(FEA_Cantilever3D src/main_cantilever_3d.cpp ${FEA_HEADERS})
target_include_directories(FEA_Cantilever3D PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(FEA_Cantilever3D PRIVATE OpenMP::OpenMP_CXX)

add_executable(FEA_PlateHole3D src/main_plate_hole_3d.cpp ${FEA_HEADERS})
target_include_directories(FEA_PlateHole3D PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(FEA_PlateHole3D PRIVATE OpenMP::OpenMP_CXX)

add_executable(FEA_Lame3D src/main_lame_3d.cpp ${FEA_HEADERS})
target_include_directories(FEA_Lame3D PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(FEA_Lame3D PRIVATE OpenMP::OpenMP_CXX)

# ------------------------------------------------------------------
# Thermal benchmark case executables
# ------------------------------------------------------------------
add_executable(FEA_Thermal1D src/main_thermal_1d.cpp ${FEA_HEADERS})
target_include_directories(FEA_Thermal1D PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(FEA_Thermal1D PRIVATE OpenMP::OpenMP_CXX)

add_executable(FEA_ThermalAnnular src/main_thermal_annular.cpp ${FEA_HEADERS})
target_include_directories(FEA_ThermalAnnular PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(FEA_ThermalAnnular PRIVATE OpenMP::OpenMP_CXX)

add_executable(FEA_ThermalHeatGen src/main_thermal_heat_gen.cpp ${FEA_HEADERS})
target_include_directories(FEA_ThermalHeatGen PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(FEA_ThermalHeatGen PRIVATE OpenMP::OpenMP_CXX)

add_executable(FEA_ThermalFin src/main_thermal_fin.cpp ${FEA_HEADERS})
target_include_directories(FEA_ThermalFin PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(FEA_ThermalFin PRIVATE OpenMP::OpenMP_CXX)

add_executable(FEA_ThermalComposite src/main_thermal_composite.cpp ${FEA_HEADERS})
target_include_directories(FEA_ThermalComposite PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(FEA_ThermalComposite PRIVATE OpenMP::OpenMP_CXX)

add_executable(FEA_ThermalStress src/main_thermal_stress.cpp ${FEA_HEADERS})
target_include_directories(FEA_ThermalStress PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(FEA_ThermalStress PRIVATE OpenMP::OpenMP_CXX)

# ------------------------------------------------------------------
# Advanced mechanics benchmark executables (Modal, Nonlinear, Contact)
# ------------------------------------------------------------------
add_executable(FEA_Modal src/main_modal.cpp ${FEA_HEADERS})
target_include_directories(FEA_Modal PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(FEA_Modal PRIVATE OpenMP::OpenMP_CXX)

add_executable(FEA_Nonlinear src/main_nonlinear.cpp ${FEA_HEADERS})
target_include_directories(FEA_Nonlinear PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(FEA_Nonlinear PRIVATE OpenMP::OpenMP_CXX)

add_executable(FEA_Contact src/main_contact.cpp ${FEA_HEADERS})
target_include_directories(FEA_Contact PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(FEA_Contact PRIVATE OpenMP::OpenMP_CXX)

# ------------------------------------------------------------------
# Unit tests (Google Test)
# ------------------------------------------------------------------
include(FetchContent)
FetchContent_Declare(
  googletest
  URL https://github.com/google/googletest/archive/refs/tags/v1.15.2.zip
)
set(BUILD_GMOCK OFF CACHE BOOL "" FORCE)
set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

add_executable(FEA_Tests
  src/fea_test.cpp
  ${FEA_HEADERS}
)
target_include_directories(FEA_Tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(FEA_Tests PRIVATE GTest::gtest_main OpenMP::OpenMP_CXX)

# ------------------------------------------------------------------
# Custom targets
# ------------------------------------------------------------------
add_custom_target(cantilever
  COMMAND FEA_Cantilever
  WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
)

add_custom_target(cook
  COMMAND FEA_Cook
  WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
)

add_custom_target(patch
  COMMAND FEA_Patch
  WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
)

add_custom_target(serve-docs
  COMMAND python3 -m http.server 8765 -d ${CMAKE_SOURCE_DIR}/docs
  WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
)
