cmake_minimum_required(VERSION 3.6.0)

aux_source_directory(./ LOCAL_UTILS)
include_directories(./)
add_library(local_utils SHARED ${LOCAL_UTILS})
install(TARGETS local_utils LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR})