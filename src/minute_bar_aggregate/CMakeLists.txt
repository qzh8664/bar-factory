cmake_minimum_required(VERSION 3.0.0)

SET(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -Wl,-rpath,'$ORIGIN/lib/'")
aux_source_directory(./common LOCAL_COMM)
include_directories(./)
add_executable(minute_bar_aggregate minute_bar_aggregate.cpp ${LOCAL_COMM})
target_link_libraries(minute_bar_aggregate PRIVATE PRIVATE spdlog pthread local_utils
        mysqlpp
        mysqlclient
        mongocxx
        bsoncxx)
install(TARGETS minute_bar_aggregate DESTINATION ${CMAKE_INSTALL_BINDIR})