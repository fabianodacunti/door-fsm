cmake_minimum_required(VERSION 3.13)
project(door_fsm C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

# The state machine, implemented with switch-case (article 3).
# It does not depend on hardware, a HAL or an RTOS.
add_library(door_fsm src/door_fsm.c)

enable_testing()

foreach(impl door_fsm)
    target_include_directories(${impl} PUBLIC include)
    if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(${impl} PRIVATE -Wall -Wextra -Wpedantic -Wswitch-enum)
    elseif(MSVC)
        target_compile_options(${impl} PRIVATE /W4)
    endif()

    # The tests, run on a PC.
    add_executable(test_${impl} tests/test_door_fsm.c tests/fake_door_platform.c)
    target_include_directories(test_${impl} PRIVATE tests)
    target_link_libraries(test_${impl} PRIVATE ${impl})
    add_test(NAME ${impl}_tests COMMAND test_${impl})
endforeach()
