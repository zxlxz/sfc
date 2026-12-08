# config
set(CMAKE_CXX_STANDARD 23)

if (CMAKE_BUILD_TYPE MATCHES "Release|RelWithDebInfo")
  set(CMAKE_INTERPROCEDURAL_OPTIMIZATION ON)
else()
  set(CMAKE_INTERPROCEDURAL_OPTIMIZATION OFF)
endif()

# include
include_directories(.)

# options
add_compile_options(-Wall -Wextra)

# sfc
enable_testing()
add_subdirectory(sfc)
