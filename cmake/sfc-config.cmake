# cmake config file for the sfc library

# sfc
get_filename_component(_SFC_PATH "${CMAKE_CURRENT_LIST_DIR}/.." ABSOLUTE)

add_library(sfc INTERFACE IMPORTED)
set_target_properties(sfc PROPERTIES
  INTERFACE_COMPILE_FEATURES    cxx_std_23
  INTERFACE_INCLUDE_DIRECTORIES "${_SFC_PATH}/src"
  INTERFACE_LINK_DIRECTORIES    "${_SFC_PATH}/lib"
  IMPORTED_LIBNAME sfc)
