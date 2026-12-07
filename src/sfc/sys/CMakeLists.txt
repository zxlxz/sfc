

if (WIN32)
  sfc_add_mod(windows)
endif()

if(LINUX OR APPLE)
  sfc_add_mod(posix)
endif()
