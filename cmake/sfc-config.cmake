# cmake config file for the sfc library

# sfc
get_filename_component(SFC_PATH "${CMAKE_CURRENT_LIST_DIR}/.." ABSOLUTE)

set(SFC_SRC_DIR "${SFC_PATH}/src")
set(SFC_LIB_DIR "${SFC_PATH}/lib")
set(SFC_LIBRARY "${SFC_LIB_DIR}/${CMAKE_STATIC_LIBRARY_PREFIX}sfc${CMAKE_STATIC_LIBRARY_SUFFIX}")

add_library(sfc STATIC IMPORTED)
set_target_properties(sfc PROPERTIES
  INTERFACE_COMPILE_FEATURES    cxx_std_23
  INTERFACE_INCLUDE_DIRECTORIES "${SFC_SRC_DIR}"
  IMPORTED_LOCATION             "${SFC_LIBRARY}")
