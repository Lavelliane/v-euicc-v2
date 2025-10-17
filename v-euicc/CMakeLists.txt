cmake_minimum_required(VERSION 3.10)
project(v-euicc C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

# Compiler flags
set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -Wall -Wextra")

# Find required packages
find_package(PkgConfig REQUIRED)

# Source files
set(DAEMON_SOURCES
    src/main.c
    src/protocol.c
    src/logger.c
    src/euicc_state.c
    src/apdu_handler.c
)

# Create daemon executable
add_executable(v-euicc-daemon ${DAEMON_SOURCES})

# Include directories
target_include_directories(v-euicc-daemon PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

# Installation
install(TARGETS v-euicc-daemon RUNTIME DESTINATION bin)

# Print configuration
message(STATUS "v-euicc daemon build configuration:")
message(STATUS "  C Compiler: ${CMAKE_C_COMPILER}")
message(STATUS "  Build type: ${CMAKE_BUILD_TYPE}")


