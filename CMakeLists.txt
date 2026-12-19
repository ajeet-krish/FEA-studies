cmake_minimum_required(VERSION 3.15)
project(FEAStudies VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR AND NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

# The solver product is consumed from a pinned tagged release. During local
# development before a release is public, point CRUCIBLE_FEA_SOURCE_DIR at a
# local crucible-fea checkout to use it directly.
set(CRUCIBLE_FEA_SOURCE_DIR "" CACHE PATH "Optional local path to the crucible-fea checkout")
set(CRUCIBLE_FEA_TAG "v1.0.0" CACHE STRING "Tag of crucible-fea to fetch when no local path is set")
set(CRUCIBLE_BUILD_CLI OFF CACHE BOOL "" FORCE)
set(CRUCIBLE_BUILD_TESTS OFF CACHE BOOL "" FORCE)

if(CRUCIBLE_FEA_SOURCE_DIR)
  message(STATUS "Using local crucible-fea source: ${CRUCIBLE_FEA_SOURCE_DIR}")
  add_subdirectory("${CRUCIBLE_FEA_SOURCE_DIR}" "${CMAKE_BINARY_DIR}/_crucible_fea")
else()
  include(FetchContent)
  FetchContent_Declare(crucible-fea
    GIT_REPOSITORY https://github.com/ajeet-krish/crucible-fea.git
    GIT_TAG ${CRUCIBLE_FEA_TAG}
    GIT_SHALLOW TRUE)
  FetchContent_MakeAvailable(crucible-fea)
endif()

# ------------------------------------------------------------------
# Case-study and benchmark drivers
# ------------------------------------------------------------------
set(STUDY_TARGETS
  FEA_Cantilever:studies/main_cantilever.cpp
  FEA_Michell:studies/main_michell.cpp
  FEA_Cook:studies/main_cook.cpp
  FEA_LBracket:studies/main_lbracket.cpp
  FEA_Patch:studies/main_patch.cpp
  FEA_PlateHole:studies/main_plate_hole.cpp
  FEA_AdaptHole:studies/main_adapt_hole.cpp
  FEA_ThermalCylinder:studies/main_thermal.cpp
  FEA_Cantilever3D:studies/main_cantilever_3d.cpp
  FEA_PlateHole3D:studies/main_plate_hole_3d.cpp
  FEA_Lame3D:studies/main_lame_3d.cpp
  FEA_Thermal1D:studies/main_thermal_1d.cpp
  FEA_ThermalAnnular:studies/main_thermal_annular.cpp
  FEA_ThermalHeatGen:studies/main_thermal_heat_gen.cpp
  FEA_ThermalFin:studies/main_thermal_fin.cpp
  FEA_ThermalComposite:studies/main_thermal_composite.cpp
  FEA_ThermalStress:studies/main_thermal_stress.cpp
  FEA_Modal:studies/main_modal.cpp
  FEA_Nonlinear:studies/main_nonlinear.cpp
  FEA_Contact:studies/main_contact.cpp
  FEA_LugBracket:studies/main_lug_bracket.cpp
  FEA_NozzleThermoelastic:studies/main_nozzle_thermoelastic.cpp
  FEA_RegenChamber:studies/main_regen_chamber.cpp
  FEA_BipodFlexure:studies/main_bipod_flexure.cpp
  FEA_ActuatorHousing:studies/main_actuator_housing.cpp
  FEA_CubeSatRadiator:studies/main_cubesat_radiator.cpp
  FEA_GridFin:studies/main_grid_fin.cpp
  FEA_GtWingFSI:studies/main_gt_wing_fsi.cpp
  FEA_GtWingModal:studies/main_gt_wing_modal.cpp
  FEA_BrakeRotor:studies/main_brake_rotor.cpp
  FEA_CompliantGripper:studies/main_compliant_gripper.cpp
  FEA_RoverWheel:studies/main_rover_wheel.cpp
  FEA_SuspensionUpright:studies/main_suspension_upright.cpp
  FEA_Scaling:studies/main_scaling.cpp
  FEA_ColdPlate:studies/main_coldplate.cpp
  FEA_QDDThermal:studies/main_qdd_thermal.cpp
  FEA_QDDHousing:studies/main_qdd_housing.cpp
  FEA_QDDCarrier:studies/main_qdd_carrier.cpp
  FEA_QDDPin:studies/main_qdd_pin.cpp
  FEA_QDDGearSlice:studies/main_qdd_gear_slice.cpp
)

foreach(entry ${STUDY_TARGETS})
  string(REPLACE ":" ";" pair ${entry})
  list(GET pair 0 tgt)
  list(GET pair 1 src)
  add_executable(${tgt} ${src})
  target_include_directories(${tgt} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/studies)
  target_link_libraries(${tgt} PRIVATE crucible_fea)
endforeach()

add_custom_target(serve-docs
  COMMAND python3 -m http.server 8765 -d ${CMAKE_SOURCE_DIR}/docs
  WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
)
