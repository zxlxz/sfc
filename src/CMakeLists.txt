# config
if (CMAKE_BUILD_TYPE MATCHES "Release")
  set(CMAKE_INTERPROCEDURAL_OPTIMIZATION ON)
endif()

if (CMAKE_BUILD_TYPE MATCHES "Debug|RelWithDebInfo")
  add_compile_options(-fsanitize=address,undefined)
  add_link_options(-fsanitize=address,undefined)
endif()

# include
include_directories(.)

# options
add_compile_options(-Wall -Wextra)

# sfc
enable_testing()
add_subdirectory(sfc)
