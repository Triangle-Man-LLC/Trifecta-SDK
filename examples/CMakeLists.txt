cmake_minimum_required(VERSION 3.10)
project(TrifectaExamples C)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)

# Bring in the actual Trifecta-Driver module
add_subdirectory(${CMAKE_SOURCE_DIR}/../ TrifectaDriver_build)

# Copy the replay CSV fixtures from the tests folder so that
# example_replay can run out of the box.
file(GLOB EXAMPLE_CSVS "${CMAKE_SOURCE_DIR}/../tests/test_resources/*.csv")
foreach(csv ${EXAMPLE_CSVS})
    get_filename_component(name "${csv}" NAME)
    configure_file("${csv}" "${CMAKE_BINARY_DIR}/test_resources/${name}" COPYONLY)
endforeach()

# Collect all example .c files; each one becomes its own executable.
file(GLOB EXAMPLE_SOURCES *.c)
message(STATUS "Example sources: ${EXAMPLE_SOURCES}")

foreach(EXAMPLE_FILE ${EXAMPLE_SOURCES})
    get_filename_component(EXAMPLE_NAME ${EXAMPLE_FILE} NAME_WE)

    add_executable(${EXAMPLE_NAME} ${EXAMPLE_FILE})

    target_link_libraries(${EXAMPLE_NAME}
        PRIVATE
            DriverTrifecta
            m
    )
endforeach()
