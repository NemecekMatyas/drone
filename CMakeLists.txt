cmake_minimum_required(VERSION 3.16)
project(drone C CXX)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)

include_directories(
  hardware/sensors
  hardware/peripherals
  control
  communication
  lib
)

add_subdirectory(hardware/sensors/imu)
add_subdirectory(hardware/sensors/gps)
add_subdirectory(control/stabilization)
add_subdirectory(integration/flight_controller)
