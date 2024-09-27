cmake_minimum_required(VERSION 3.0.0)

message("-- use ctp version ${ctp_version}")
aux_source_directory(./ TICK_UP)
aux_source_directory(./common UP_COMMON)
list(APPEND TICK_UP ${UP_COMMON})
add_executable(tick_csv_up ${TICK_UP})
target_link_libraries(tick_csv_up PRIVATE
        spdlog
        pthread
        mongocxx
        bsoncxx
        jsoncpp
        local_utils
        mysqlpp)
install(TARGETS tick_csv_up DESTINATION ${CMAKE_INSTALL_BINDIR})

