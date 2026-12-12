if(CONFIG_CAM_IR)
  zephyr_include_directories(include)
  zephyr_library()
  zephyr_library_sources(
    src/cam_ir.c
    src/cam_ir_models.c
  )
endif()
