foreach(required_variable N_LORN_EXECUTABLE NETWORK_CSV SHIPMENTS_CSV REPORT_CSV TEST_DIRECTORY)
    if(NOT DEFINED ${required_variable})
        message(FATAL_ERROR "Missing required variable: ${required_variable}")
    endif()
endforeach()

file(REMOVE "${REPORT_CSV}")
execute_process(
    COMMAND "${N_LORN_EXECUTABLE}" optimize "${NETWORK_CSV}" "${SHIPMENTS_CSV}"
            --weight distance --output "${REPORT_CSV}"
    RESULT_VARIABLE sample_result
    OUTPUT_VARIABLE sample_output
    ERROR_VARIABLE sample_error
)
if(NOT sample_result EQUAL 0)
    message(FATAL_ERROR "Sample report command failed: ${sample_error}")
endif()
string(FIND "${sample_output}" "Summary: 3/4 shipments assigned" summary_position)
if(summary_position LESS 0)
    message(FATAL_ERROR "The CLI summary must count all shipments after batch allocation")
endif()
if(NOT EXISTS "${REPORT_CSV}")
    message(FATAL_ERROR "The allocation report was not created")
endif()

file(READ "${REPORT_CSV}" sample_report)
set(expected_header "shipment_id,priority,origin,destination,load_kg,status,route,distance_km,travel_time_min,cost_inr,objective,objective_value")
string(FIND "${sample_report}" "${expected_header}" header_position)
if(header_position LESS 0)
    message(FATAL_ERROR "Allocation report header is missing or incorrect")
endif()

string(REGEX MATCHALL "\n" sample_newlines "${sample_report}")
list(LENGTH sample_newlines sample_line_count)
if(NOT sample_line_count EQUAL 5)
    message(FATAL_ERROR "Expected one header plus one report row per sample shipment")
endif()

string(FIND "${sample_report}" "NLR-001,5,Delhi,Mumbai,3000,ASSIGNED," assigned_position)
if(assigned_position LESS 0)
    message(FATAL_ERROR "Allocation report does not contain the expected assigned shipment")
endif()
string(FIND "${sample_report}" "NLR-004,2,Jaipur,Mumbai,900,UNASSIGNED,,,,,distance," unassigned_position)
if(unassigned_position LESS 0)
    message(FATAL_ERROR "Allocation report does not preserve the unassigned shipment outcome")
endif()

file(READ "${NETWORK_CSV}" network_before)
execute_process(
    COMMAND "${N_LORN_EXECUTABLE}" optimize "${NETWORK_CSV}" "${SHIPMENTS_CSV}"
            --output "${NETWORK_CSV}"
    RESULT_VARIABLE collision_result
    OUTPUT_VARIABLE collision_output
    ERROR_VARIABLE collision_error
)
if(collision_result EQUAL 0)
    message(FATAL_ERROR "The CLI allowed the report to replace its network input")
endif()
file(READ "${NETWORK_CSV}" network_after)
if(NOT network_before STREQUAL network_after)
    message(FATAL_ERROR "The network input changed after a rejected output-path collision")
endif()



file(READ "${SHIPMENTS_CSV}" shipments_before)
execute_process(
    COMMAND "${N_LORN_EXECUTABLE}" optimize "${NETWORK_CSV}" "${SHIPMENTS_CSV}"
            --output "${SHIPMENTS_CSV}"
    RESULT_VARIABLE shipment_collision_result
    OUTPUT_VARIABLE shipment_collision_output
    ERROR_VARIABLE shipment_collision_error
)
if(shipment_collision_result EQUAL 0)
    message(FATAL_ERROR "The CLI allowed the report to replace its shipments input")
endif()
file(READ "${SHIPMENTS_CSV}" shipments_after)
if(NOT shipments_before STREQUAL shipments_after)
    message(FATAL_ERROR "The shipments input changed after a rejected output-path collision")
endif()



execute_process(
    COMMAND "${N_LORN_EXECUTABLE}" route "${NETWORK_CSV}" Delhi Mumbai
            --output "${TEST_DIRECTORY}/route-report-must-not-exist.csv"
    RESULT_VARIABLE route_output_result
    OUTPUT_VARIABLE route_output
    ERROR_VARIABLE route_output_error
)
if(route_output_result EQUAL 0)
    message(FATAL_ERROR "The route command accepted the optimize-only --output option")
endif()

execute_process(
    COMMAND "${N_LORN_EXECUTABLE}" optimize "${NETWORK_CSV}" "${SHIPMENTS_CSV}"
            --output "${TEST_DIRECTORY}/first-report.csv"
            --output "${TEST_DIRECTORY}/second-report.csv"
    RESULT_VARIABLE duplicate_output_result
    OUTPUT_VARIABLE duplicate_output
    ERROR_VARIABLE duplicate_output_error
)
if(duplicate_output_result EQUAL 0)
    message(FATAL_ERROR "The optimize command accepted duplicate --output options")
endif()

set(quoted_network "${TEST_DIRECTORY}/quoted-network.csv")
set(quoted_shipments "${TEST_DIRECTORY}/quoted-shipments.csv")
set(quoted_report "${TEST_DIRECTORY}/quoted-report.csv")
file(WRITE "${quoted_network}" "from,to,distance_km,travel_time_min,cost_inr,capacity_kg,active\n\"Origin, Sector\",\"Hub \"\"A\"\"\",1,2,3,100,true\n")
file(WRITE "${quoted_shipments}" "shipment_id,origin,destination,load_kg,priority\nQ-001,\"Origin, Sector\",\"Hub \"\"A\"\"\",25,1\n")
execute_process(
    COMMAND "${N_LORN_EXECUTABLE}" optimize "${quoted_network}" "${quoted_shipments}"
            --output "${quoted_report}"
    RESULT_VARIABLE quoted_result
    OUTPUT_VARIABLE quoted_output
    ERROR_VARIABLE quoted_error
)
if(NOT quoted_result EQUAL 0)
    message(FATAL_ERROR "Quoted-identifier report command failed: ${quoted_error}")
endif()
file(READ "${quoted_report}" quoted_content)
string(FIND "${quoted_content}" "\"Origin, Sector -> Hub \"\"A\"\"\"" quoted_route_position)
if(quoted_route_position LESS 0)
    message(FATAL_ERROR "Route values containing commas and quotes were not escaped correctly")
endif()
