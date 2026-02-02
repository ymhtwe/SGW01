set(PARTITION_TABLE_CSV partitions.csv)
# The following four lines of boilerplate have to be in your project's CMakeLists
# in this exact order for cmake to work correctly
# Basic CMake setup
cmake_minimum_required(VERSION 3.16)

# Include the ESP-IDF project configuration
include($ENV{IDF_PATH}/tools/cmake/project.cmake)

# Define the project name
project(SGW01_SIM7600_V1)

set(PARTITION_TABLE_CSV partitions.csv)

