cmake_minimum_required(VERSION 3.0.0)

SET(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -g -Wl,-rpath,'$ORIGIN/lib/'")
#[[aux_source_directory(./ FUTURE_FILTER)
aux_source_directory(./module_detail MODULE_DETAIL)
aux_source_directory(./common LOCAL_COMM)
aux_source_directory(./zmq_conn LOCAL_ZMQ)
aux_source_directory(./md MD_FILE)
aux_source_directory(./module MODULE)]]
aux_source_directory(./factor_calc FACTOR_CALC)
include_directories(./)
include_directories(./include)
add_executable(volume_bar_factor volume_bar_factor.cpp ${LOCAL_ZMQ} ${MD_FILE} ${FACTOR_CALC} ${MODULE} ${MODULE_DETAIL})
target_link_libraries(volume_bar_factor PRIVATE spdlog pthread local_utils
        mysqlpp
        mongocxx
        bsoncxx
        thostmduserapi
        ta_lib
        zmq)
install(TARGETS volume_bar_factor DESTINATION ${CMAKE_INSTALL_BINDIR})