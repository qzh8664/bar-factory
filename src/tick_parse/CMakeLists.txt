cmake_minimum_required(VERSION 3.6.0)

SET(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -g -Wl,-rpath,'$ORIGIN/lib/'")
aux_source_directory(./ FUTURE_FILTER)
aux_source_directory(./module_detail MODULE_DETAIL)
aux_source_directory(./common LOCAL_COMM)
aux_source_directory(./zmq_conn LOCAL_ZMQ)
aux_source_directory(./md MD_FILE)
aux_source_directory(./module MODULE)
aux_source_directory(./memory_data_cache MEMORY_DATA_CACHE)
aux_source_directory(./new_module NEW_MODULE)
include_directories(./)
#add_executable(tick_parse ./tick_parse.cpp ${LOCAL_ZMQ} ${LOCAL_COMM} ${MODULE} ${MODULE_DETAIL})
#target_link_libraries(tick_parse PRIVATE spdlog pthread local_utils mysqlpp
#        mysqlclient
#        mongocxx
#        bsoncxx
#        zmq
##        profiler
##        asan
#        )
#install(TARGETS tick_parse DESTINATION ${CMAKE_INSTALL_BINDIR})

add_executable(on_line_tick_parse ./on_line_tick_parse.cpp ${LOCAL_ZMQ} ${MD_FILE} ${LOCAL_COMM}
        ${MODULE} ${MODULE_DETAIL} ${MEMORY_DATA_CACHE} ${NEW_MODULE})
target_link_libraries(on_line_tick_parse PRIVATE spdlog pthread local_utils
        libhiredis.a
        mongocxx
        bsoncxx
        thostmduserapi_se
        zmq)
install(TARGETS on_line_tick_parse DESTINATION ${CMAKE_INSTALL_BINDIR})