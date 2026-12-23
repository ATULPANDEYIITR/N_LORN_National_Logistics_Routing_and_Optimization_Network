cmake_minimum_required(VERSION 3.20)

project(N_LORN_National_Logistics_Routing_and_Optimization_Network
        VERSION 1.0.0
        DESCRIPTION "Capacity-aware logistics routing and shipment allocation"
        LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(n_lorn_core
    src/csv.cpp
    src/routing.cpp
)
target_include_directories(n_lorn_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

add_executable(n_lorn src/main.cpp)
target_link_libraries(n_lorn PRIVATE n_lorn_core)

if(MSVC)
    target_compile_options(n_lorn_core PRIVATE /W4 /permissive-)
    target_compile_options(n_lorn PRIVATE /W4 /permissive-)
else()
    target_compile_options(n_lorn_core PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    target_compile_options(n_lorn PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

include(CTest)
if(BUILD_TESTING)
    add_executable(n_lorn_tests tests/test_routing.cpp)
    target_link_libraries(n_lorn_tests PRIVATE n_lorn_core)
    if(MSVC)
        target_compile_options(n_lorn_tests PRIVATE /W4 /permissive-)
    else()
        target_compile_options(n_lorn_tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    endif()

    add_test(NAME routing_unit_tests COMMAND n_lorn_tests)
    add_test(NAME cli_help COMMAND n_lorn --help)
    add_test(NAME cli_route_example
             COMMAND n_lorn route ${CMAKE_CURRENT_SOURCE_DIR}/examples/network.csv Delhi Mumbai --weight distance --load-kg 1200)
    add_test(NAME cli_optimize_example
             COMMAND n_lorn optimize ${CMAKE_CURRENT_SOURCE_DIR}/examples/network.csv ${CMAKE_CURRENT_SOURCE_DIR}/examples/shipments.csv --weight distance)
    add_test(NAME cli_optimize_report
             COMMAND "${CMAKE_COMMAND}"
                     "-DN_LORN_EXECUTABLE=$<TARGET_FILE:n_lorn>"
                     "-DNETWORK_CSV=${CMAKE_CURRENT_SOURCE_DIR}/examples/network.csv"
                     "-DSHIPMENTS_CSV=${CMAKE_CURRENT_SOURCE_DIR}/examples/shipments.csv"
                     "-DREPORT_CSV=${CMAKE_CURRENT_BINARY_DIR}/test-allocation-report.csv"
                     "-DTEST_DIRECTORY=${CMAKE_CURRENT_BINARY_DIR}"
                     -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/verify_allocation_report.cmake")
    add_test(NAME cli_route_unreachable
             COMMAND n_lorn route ${CMAKE_CURRENT_SOURCE_DIR}/examples/network.csv Delhi MissingNode)
    add_test(NAME cli_invalid_weight
             COMMAND n_lorn route ${CMAKE_CURRENT_SOURCE_DIR}/examples/network.csv Delhi Mumbai --weight energy)
    set_tests_properties(cli_route_unreachable cli_invalid_weight PROPERTIES WILL_FAIL TRUE)
    set_tests_properties(cli_route_example PROPERTIES
                         PASS_REGULAR_EXPRESSION "Objective \\(distance\\): 1470\\.00 km")
    set_tests_properties(routing_unit_tests cli_help cli_route_example cli_optimize_example
                         cli_optimize_report cli_route_unreachable cli_invalid_weight
                         PROPERTIES WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})
endif()

install(TARGETS n_lorn RUNTIME DESTINATION bin)
