cmake_minimum_required(VERSION 3.0.0)

SET(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -Wl,-rpath,'$ORIGIN/lib/'")
aux_source_directory(./ TEST_SRC)

include_directories(./)
add_executable(benchmark_test ${TEST_SRC})
target_link_libraries(benchmark_test PRIVATE benchmark  pthread)
#install(TARGETS benchmark_test DESTINATION ${CMAKE_INSTALL_BINDIR})
