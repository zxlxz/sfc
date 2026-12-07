
# utils
function(sfc_add_mod MOD)
  set(_CC_SOURCES)
  file(GLOB_RECURSE _CC_SOURCES CONFIGURE_DEPENDS "${MOD}/*.cc")
  target_sources(sfc PRIVATE ${_CC_SOURCES})

  set(_CXX_SOURCES)
  file(GLOB_RECURSE _CXX_SOURCES CONFIGURE_DEPENDS "${MOD}/*.cxx")
  target_sources(sfc-test PRIVATE ${_CXX_SOURCES})
endfunction()

# sfc
add_library(sfc)
target_include_directories(sfc PUBLIC ${_SFC_PATH})
target_compile_features(sfc PUBLIC cxx_std_23)
target_compile_options(sfc PRIVATE -Wall -Wextra)

# sfc-test
add_executable(sfc-test)
target_link_libraries(sfc-test sfc)
target_compile_options(sfc-test PRIVATE -Wall -Wextra)
add_test(NAME sfc-test COMMAND sfc-test)

# sfc: modules
sfc_add_mod(alloc)
sfc_add_mod(app)
sfc_add_mod(collections)
sfc_add_mod(core)
sfc_add_mod(env)
sfc_add_mod(ffi)
sfc_add_mod(fs)
sfc_add_mod(io)
sfc_add_mod(log)
sfc_add_mod(serde)
sfc_add_mod(sync)
sfc_add_mod(test)
sfc_add_mod(thread)
sfc_add_mod(time)
add_subdirectory(sys)
