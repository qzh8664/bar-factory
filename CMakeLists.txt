cmake_minimum_required(VERSION 3.16)
project(sim_trader_server)

set(CMAKE_CXX_STANDARD 17)
add_definitions(-DNDEBUG)
# 内存泄露检测
add_compile_options(-fno-omit-frame-pointer -fsanitize-recover=address)
link_directories(/root/anaconda3/lib/)

cmake_host_system_information(RESULT PRETTY_NAME QUERY DISTRIB_PRETTY_NAME)
message(STATUS "${PRETTY_NAME}")

cmake_host_system_information(RESULT DISTRO QUERY DISTRIB_INFO)
foreach(VAR IN LISTS DISTRO)
        message(STATUS "${VAR}=`${${VAR}}`")
        if (${VAR} STREQUAL DISTRO_NAME)
                set(SYSTEM_VER ${${VAR}})
        endif ()
endforeach()

set(CXX_FLAGS
                -g
        # -DVALGRIND
        -DNDEBUG
        -DCHECK_PTHREAD_RETURN_VALUE
        -D_FILE_OFFSET_BITS=64
        -Wall
        -Wextra
        -Werror
        -Wconversion
        -Wno-unused-parameter
        -Wold-style-cast
        -Woverloaded-virtual
        -Wpointer-arith
        -Wshadow
        -Wwrite-strings
        -march=native
        # -MMD
        -std=c++17
        -rdynamic
        )
#set(ctp_version v6.7.0)
set(ctp_version v6.6.1_20210406)
# 增加-D_GLIBCXX_USE_CXX11_ABI=0 是作为GCC编译版本和动态库版本不一致的问题的解决方法
add_definitions(-DZMQ_BUILD_DRAFT_API)
SET(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -Wl,-rpath,'/opt/software/lib64/'")
if ("${SYSTEM_VER}" STREQUAL Ubuntu)
        SET(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -Wl,-rpath,'$ORIGIN/../ubuntu_lib/'")
ELSE ()
        SET(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -Wl,-rpath,'$ORIGIN/../lib/'")
endif ()
#SET(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -Wl,-rpath,'$ORIGIN/../ubuntu_lib/'")
SET(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -Wl,-rpath,'/usr/lib64/mysql'")
SET(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -Wl,-rpath,'$ORIGIN/../ctp_lib/${ctp_version}/lib64/'")
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
SET(CMAKE_INSTALL_BINDIR ${CMAKE_CURRENT_SOURCE_DIR}/bin)
if ("${SYSTEM_VER}" STREQUAL Ubuntu)
        SET(CMAKE_INSTALL_LIBDIR ${CMAKE_CURRENT_SOURCE_DIR}/ubuntu_lib)
ELSE ()
        SET(CMAKE_INSTALL_LIBDIR ${CMAKE_CURRENT_SOURCE_DIR}/lib)
endif ()
message(${CMAKE_EXE_LINKER_FLAGS})
message("-- use ctp version ${ctp_version}")
include_directories(/usr/include)
include_directories(./src/third_party/mysql)
include_directories(./src/third_party/mongocxx/v_noabi)
include_directories(./src/third_party/bsoncxx/v_noabi)
include_directories(./src/third_party/bsoncxx/v_noabi/bsoncxx/third_party/mnmlstc)
include_directories(./src/third_party/)
include_directories(./src/)
include_directories(./src/include)
include_directories(./src/third_party/oracle/include)
include_directories(./src/common)
include_directories(./src/utils)
include_directories(./src/md)
include_directories(./src/muduo_adaptor)
include_directories(./src/zmq_conn)
include_directories(./src/third_party/bsoncxx/third_party/mnmlstc)
include_directories(./ctp_lib/${ctp_version}/include)
if ("${SYSTEM_VER}" STREQUAL Ubuntu)
        link_directories(/usr/lib/x86_64-linux-gnu/)
        link_directories(./ubuntu_lib)
ELSE ()
        link_directories(./lib)
endif ()
#link_directories(./ubuntu_lib)
link_directories(./ctp_lib)
link_directories(./ctp_lib/${ctp_version}/lib64)
link_directories(/usr/lib64/mysql)
link_directories(/root/anaconda3/lib/)
link_directories(/opt/software/lib64)


aux_source_directory(./src/common COMMON)
#aux_source_directory(./src/utils UTILS)
aux_source_directory(./src/memory_data MEMORY_DATA)
aux_source_directory(./src/entity ENTITY)
aux_source_directory(./src/trade TRADE)
aux_source_directory(./src/md MD)
aux_source_directory(./src/muduo_adaptor MUDUO)
aux_source_directory(./src/zmq_conn ZMQ)
aux_source_directory(./src/third_party/muduo/base MUD_BASE)
aux_source_directory(./src/third_party/muduo/net MUD_NET)
aux_source_directory(./src/third_party/muduo/net/poller MUD_NET_POLLER)
#aux_source_directory(./src SRC)
set(SRC ./src/sim_trader_server.cpp)
list(APPEND ALL_DIR ${COMMON})
list(APPEND ALL_DIR ${MEMORY_DATA})
list(APPEND ALL_DIR ${ENTITY})
list(APPEND ALL_DIR ${TRADE})
list(APPEND ALL_DIR ${MD})
list(APPEND ALL_DIR ${ZMQ})
list(APPEND ALL_DIR ${MUDUO})
list(APPEND ALL_DIR ${MUD_BASE})
list(APPEND ALL_DIR ${MUD_NET})
list(APPEND ALL_DIR ${MUD_NET_POLLER})
list(APPEND SRC ${ALL_DIR})
set(TEST_CLIENT ./src/test_client.cpp)
list(APPEND SRC ${ALL_DIR})
list(APPEND TEST_CLIENT ${ALL_DIR})
add_executable(sim_trader_server ${SRC})
#add_executable(test_client ${TEST_CLIENT})
add_subdirectory(src/utils)
#add_subdirectory(src/tonglian_minute_bar)
add_subdirectory(src/future_filter)
add_subdirectory(src/tick_parse)
add_subdirectory(src/csv_tick_parse)
add_subdirectory(src/bar_csv)
add_subdirectory(src/bar_factory)
#add_subdirectory(src/on_line_bar_factory)
#add_subdirectory(src/minute_bar_aggregate)
#add_subdirectory(src/tick_up)
#add_subdirectory(src/volume_bar_factor)
#add_subdirectory(src/interface_lib)
target_link_libraries(sim_trader_server
        #        asan
        thostmduserapi
        spdlog
        pthread
        mysqlpp
        mysqlclient
        bsoncxx
        mongocxx
        local_utils)
add_executable(my_test test.cpp)
install(TARGETS sim_trader_server DESTINATION ${CMAKE_INSTALL_BINDIR})
install(TARGETS my_test DESTINATION ${CMAKE_INSTALL_BINDIR})
