cmake_minimum_required(VERSION 3.6.0)

#add_definitions(-DZMQ_BUILD_DRAFT_API  -D_GLIBCXX_USE_CXX11_ABI=0)
set(ctp_version v6.6.1_20210406)
SET(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -Wl,-rpath,'$ORIGIN/lib/'")
SET(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -Wl,-rpath,'$ORIGIN/ctp_lib/'")
SET(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -Wl,-rpath,'/usr/lib/oracle/11.2/client64/lib'")

message("-- use ctp version ${ctp_version}")

include_directories(../include)
aux_source_directory(./ CSV_SRC)
add_executable(bar_csv ${CSV_SRC} ${CSV_COMMON})
target_link_libraries(bar_csv PRIVATE thostmduserapi_se
        spdlog
        pthread
        mongocxx
        bsoncxx
        jsoncpp
        local_utils)
install(TARGETS bar_csv DESTINATION ${CMAKE_INSTALL_BINDIR})

