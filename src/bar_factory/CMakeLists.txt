cmake_minimum_required(VERSION 3.6.0)
add_definitions(-Wall -std=c++17)
SET(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -Wl,-rpath,'$ORIGIN/lib/'")
#SET (CMAKE_EXE_LINKER_FLAGS    "${CMAKE_EXE_LINKER_FLAGS} -g -Wl,-rpath,'/opt/software/lib64/'" )

aux_source_directory(./his/module_detail CSV_MODULE_DETAIL)
aux_source_directory(./tick_common LOCAL_COMM)
aux_source_directory(./module MODULE)
aux_source_directory(./common_module_detail COMMON_MODULE_DETAIL)
aux_source_directory(online/zmq_conn CSV_ZMQ)
include_directories(./his)
include_directories(./)
link_directories(/opt/software/lib64)
add_executable(his_bar_factory ./his/csv_tick_parse.cpp ${LOCAL_ZMQ} ${LOCAL_COMM} ${MODULE} ${CSV_MODULE_DETAIL}
         ${CSV_ZMQ} ${COMMON_MODULE_DETAIL})
target_link_libraries(his_bar_factory PRIVATE spdlog pthread local_utils mysqlpp
        mysqlclient
        libhiredis.a
        libamqpcpp.a
#        profiler
        mongocxx
        bsoncxx
        zmq
        dl
#        profiler
#        asan
        )
aux_source_directory(online/module_detail ONLINE_MODULE_DETAIL)
aux_source_directory(./tick_common LOCAL_COMM)
aux_source_directory(online/md ONLINE_MD)
aux_source_directory(online/zmq_conn ONLINE_ZMQ)
aux_source_directory(./module CSV_MODULE)
include_directories(online/)
link_directories(/opt/software/lib64)
add_executable(online_bar_factory online/on_line_tick_parse.cpp
         ${LOCAL_COMM} ${MODULE} ${ONLINE_MODULE_DETAIL}
         ${ONLINE_MD} ${ONLINE_ZMQ} ${COMMON_MODULE_DETAIL})
target_link_libraries(online_bar_factory PRIVATE spdlog pthread local_utils
        libhiredis.a
        libamqpcpp.a
        mongocxx
        bsoncxx
        thostmduserapi
        zmq
        dl)
install(TARGETS online_bar_factory DESTINATION ${CMAKE_INSTALL_BINDIR})
install(TARGETS his_bar_factory DESTINATION ${CMAKE_INSTALL_BINDIR})