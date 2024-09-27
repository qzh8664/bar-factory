cmake_minimum_required(VERSION 3.0.0)

SET(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -Wl,-rpath,'$ORIGIN/lib/'")
aux_source_directory(./common LOCAL_COMM)
include_directories(./)
add_executable(tick_data_tidy tick_data_tidy.cpp ${LOCAL_COMM})
target_link_libraries(tick_data_tidy PRIVATE spdlog pthread local_utils mysqlpp
        mysqlclient
        mongocxx
        bsoncxx)
install(TARGETS tick_data_tidy DESTINATION ${CMAKE_INSTALL_BINDIR})
