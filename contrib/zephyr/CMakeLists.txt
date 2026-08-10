if(CONFIG_LIBCSPV1)
  set(CSP_ZEPHYR ON CACHE BOOL "" FORCE)
  set(CSP_POSIX OFF CACHE BOOL "" FORCE)
  set(CSP_FREERTOS OFF CACHE BOOL "" FORCE)
  set(CSP_WINDOWS OFF CACHE BOOL "" FORCE)
  set(CSP_MACOSX OFF CACHE BOOL "" FORCE)

  set(CSP_USE_IFC_CAN OFF CACHE BOOL "" FORCE)

  add_subdirectory(../.. build)

  zephyr_interface_library_named(libcsp)
  target_include_directories(libcsp INTERFACE ${ZEPHYR_CURRENT_MODULE_DIR}/include)
  target_include_directories(libcsp INTERFACE ${CMAKE_CURRENT_BINARY_DIR}/build/include)

  zephyr_append_cmake_library(csp)
  target_link_libraries(csp PUBLIC zephyr_interface)
endif()
