cmake_minimum_required(VERSION 3.15)
project(CrucibleFEA VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(CRUCIBLE_ENABLE_EIGEN "Enable Eigen3 sparse direct LDLT backend" ON)

# Optional Homebrew libomp discovery on Apple Silicon / Intel
if(APPLE AND NOT DEFINED OpenMP_ROOT)
  foreach(_omp_candidate /opt/homebrew/opt/libomp /usr/local/opt/libomp)
    if(EXISTS "${_omp_candidate}/include/omp.h")
      set(OpenMP_ROOT "${_omp_candidate}")
      break()
    endif()
  endforeach()
endif()

find_package(OpenMP REQUIRED)

# Optional Eigen3 detection for sparse direct LDLT
set(CRUCIBLE_HAS_EIGEN 0)
set(EIGEN3_INCLUDE_DIR "")
if(CRUCIBLE_ENABLE_EIGEN)
  find_package(Eigen3 3.3 QUIET NO_MODULE)
  if(Eigen3_FOUND)
    set(CRUCIBLE_HAS_EIGEN 1)
  else()
    if(EXISTS "/opt/homebrew/include/eigen3/Eigen/Sparse")
      set(EIGEN3_INCLUDE_DIR "/opt/homebrew/include/eigen3")
    elseif(EXISTS "/usr/local/include/eigen3/Eigen/Sparse")
      set(EIGEN3_INCLUDE_DIR "/usr/local/include/eigen3")
    elseif(EXISTS "/usr/include/eigen3/Eigen/Sparse")
      set(EIGEN3_INCLUDE_DIR "/usr/include/eigen3")
    else()
      find_path(EIGEN3_INCLUDE_DIR Eigen/Sparse)
    endif()
    if(EIGEN3_INCLUDE_DIR)
      set(CRUCIBLE_HAS_EIGEN 1)
    endif()
  endif()
endif()

# ------------------------------------------------------------------
# Compiled static library: crucible_fea
# ------------------------------------------------------------------
set(FEA_HEADERS
  src/fea_types.hpp
  src/runtime.hpp
  src/registry.hpp
  src/hash.hpp
  src/verification.hpp
  src/png.hpp
  src/plots.hpp
  src/explanation.hpp
  src/mcp.hpp
  src/resource_estimate.hpp
  src/json.hpp
  src/job.hpp
  src/cli_run.hpp
  src/elements.hpp
  src/elements_3d.hpp
  src/loads_3d.hpp
  src/locking_mitigation.hpp
  src/sparse.hpp
  src/preconditioners.hpp
  src/solver.hpp
  src/mesh.hpp
  src/gmsh_io.hpp
  src/postprocess.hpp
  src/convergence.hpp
  src/adaptivity.hpp
  src/thermal.hpp
  src/thermal_3d.hpp
  src/dynamics.hpp
  src/nonlinear.hpp
  src/contact.hpp
  src/vtk_export.hpp
  src/fea.hpp
)

add_library(crucible_fea STATIC src/crucible_fea.cpp ${FEA_HEADERS})
target_include_directories(crucible_fea PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(crucible_fea PUBLIC OpenMP::OpenMP_CXX)

if(CRUCIBLE_HAS_EIGEN)
  message(STATUS "CrucibleFEA: Eigen3 sparse direct backend ENABLED")
  target_compile_definitions(crucible_fea PUBLIC CRUCIBLE_HAS_EIGEN=1)
  if(Eigen3_FOUND)
    target_link_libraries(crucible_fea PUBLIC Eigen3::Eigen)
  elseif(EIGEN3_INCLUDE_DIR)
    target_include_directories(crucible_fea PUBLIC ${EIGEN3_INCLUDE_DIR})
  endif()
else()
  message(STATUS "CrucibleFEA: Eigen3 not found, using built-in Cholesky + CG")
endif()

# ------------------------------------------------------------------
# Unified CLI executable
# ------------------------------------------------------------------
add_executable(crucible src/main_crucible.cpp)
target_link_libraries(crucible PRIVATE crucible_fea)

# ------------------------------------------------------------------
# Validation case executables
# ------------------------------------------------------------------
set(BENCHMARK_TARGETS
  FEA_Cantilever:src/main_cantilever.cpp
  FEA_Michell:src/main_michell.cpp
  FEA_Cook:src/main_cook.cpp
  FEA_LBracket:src/main_lbracket.cpp
  FEA_Patch:src/main_patch.cpp
  FEA_PlateHole:src/main_plate_hole.cpp
  FEA_AdaptHole:src/main_adapt_hole.cpp
  FEA_ThermalCylinder:src/main_thermal.cpp
  FEA_Cantilever3D:src/main_cantilever_3d.cpp
  FEA_PlateHole3D:src/main_plate_hole_3d.cpp
  FEA_Lame3D:src/main_lame_3d.cpp
  FEA_Thermal1D:src/main_thermal_1d.cpp
  FEA_ThermalAnnular:src/main_thermal_annular.cpp
  FEA_ThermalHeatGen:src/main_thermal_heat_gen.cpp
  FEA_ThermalFin:src/main_thermal_fin.cpp
  FEA_ThermalComposite:src/main_thermal_composite.cpp
  FEA_ThermalStress:src/main_thermal_stress.cpp
  FEA_Modal:src/main_modal.cpp
  FEA_Nonlinear:src/main_nonlinear.cpp
  FEA_Contact:src/main_contact.cpp
  FEA_LugBracket:src/main_lug_bracket.cpp
  FEA_NozzleThermoelastic:src/main_nozzle_thermoelastic.cpp
  FEA_RegenChamber:src/main_regen_chamber.cpp
  FEA_BipodFlexure:src/main_bipod_flexure.cpp
  FEA_ActuatorHousing:src/main_actuator_housing.cpp
  FEA_CubeSatRadiator:src/main_cubesat_radiator.cpp
  FEA_GridFin:src/main_grid_fin.cpp
  FEA_GtWingFSI:src/main_gt_wing_fsi.cpp
  FEA_GtWingModal:src/main_gt_wing_modal.cpp
  FEA_BrakeRotor:src/main_brake_rotor.cpp
  FEA_CompliantGripper:src/main_compliant_gripper.cpp
  FEA_RoverWheel:src/main_rover_wheel.cpp
  FEA_SuspensionUpright:src/main_suspension_upright.cpp
  FEA_Scaling:src/main_scaling.cpp
  FEA_ColdPlate:src/main_coldplate.cpp
  FEA_QDDThermal:src/main_qdd_thermal.cpp
  FEA_QDDHousing:src/main_qdd_housing.cpp
  FEA_QDDCarrier:src/main_qdd_carrier.cpp
  FEA_QDDPin:src/main_qdd_pin.cpp
  FEA_QDDGearSlice:src/main_qdd_gear_slice.cpp
)

foreach(entry ${BENCHMARK_TARGETS})
  string(REPLACE ":" ";" pair ${entry})
  list(GET pair 0 tgt)
  list(GET pair 1 src)
  add_executable(${tgt} ${src})
  target_link_libraries(${tgt} PRIVATE crucible_fea)
endforeach()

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

add_executable(FEA_Tests src/fea_test.cpp)
target_link_libraries(FEA_Tests PRIVATE crucible_fea GTest::gtest_main)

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
