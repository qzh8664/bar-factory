cmake_minimum_required(VERSION 3.6.0)

SET(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -Wl,-rpath,'$ORIGIN/lib/'")
include_directories(./)
add_executable(future_filter future_filter.cpp)
target_link_libraries(future_filter PRIVATE spdlog pthread local_utils mongocxx
        bsoncxx)
install(TARGETS future_filter  DESTINATION ${CMAKE_INSTALL_BINDIR})
