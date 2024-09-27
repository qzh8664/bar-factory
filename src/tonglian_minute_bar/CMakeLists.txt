cmake_minimum_required(VERSION 3.6.0)

SET(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -g -Wl,-rpath,'$ORIGIN/lib/'")
aux_source_directory(./ TONGLIAN)
include_directories(./include/)
aux_source_directory(./common LOCAL_COMM)
aux_source_directory(./zmq_conn LOCAL_ZMQ)
include_directories(./)
link_directories(./lib)
add_executable(tonglian ${TONGLIAN} ${LOCAL_COMM})
target_link_libraries(tonglian PRIVATE spdlog pthread local_utils mysqlpp
        mysqlclient
        mongocxx
        bsoncxx
        zmq
        json
        mdl_api
        #        profiler
        #        asan
        )
install(TARGETS tonglian DESTINATION ${CMAKE_INSTALL_BINDIR})
