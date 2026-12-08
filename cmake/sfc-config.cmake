# cmake config file for the sfc library

# sfc
get_filename_component(_SFC_PATH "${CMAKE_CURRENT_LIST_DIR}/.." ABSOLUTE)

set(_SFC_SRC_DIR "${_SFC_PATH}/src")
set(_SFC_LIB_DIR "${_SFC_PATH}/lib")
set(_SFC_LIBS    "${_SFC_LIB_DIR}/${CMAKE_STATIC_LIBRARY_PREFIX}sfc${CMAKE_STATIC_LIBRARY_SUFFIX}")

add_library(sfc INTERFACE)
target_compile_features(sfc INTERFACE cxx_std_23)
target_include_directories(sfc INTERFACE ${_SFC_SRC_DIR})
target_link_libraries(sfc INTERFACE ${_SFC_LIBS})
