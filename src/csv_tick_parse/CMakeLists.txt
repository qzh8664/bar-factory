cmake_minimum_required(VERSION 3.6.0)
add_definitions(-Wall -std=c++17)
SET(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -Wl,-rpath,'$ORIGIN/lib/'")
#SET (CMAKE_EXE_LINKER_FLAGS    "${CMAKE_EXE_LINKER_FLAGS} -g -Wl,-rpath,'/opt/software/lib64/'" )
aux_source_directory(./ FUTURE_FILTER)
aux_source_directory(./module_detail CSV_MODULE_DETAIL)
aux_source_directory(./common LOCAL_COMM)
aux_source_directory(./module CSV_MODULE)
aux_source_directory(./new_module CSV_NEW_MODULE)
include_directories(./)
link_directories(/opt/software/lib64)
add_executable(csv_tick_parse csv_tick_parse.cpp ${LOCAL_ZMQ} ${LOCAL_COMM} ${CSV_MODULE} ${CSV_MODULE_DETAIL}
        ${CSV_NEW_MODULE})
target_link_libraries(csv_tick_parse PRIVATE spdlog pthread local_utils mysqlpp
        mysqlclient
#        profiler
        mongocxx
        bsoncxx
        zmq
#        profiler
#        asan
        )
install(TARGETS csv_tick_parse DESTINATION ${CMAKE_INSTALL_BINDIR})