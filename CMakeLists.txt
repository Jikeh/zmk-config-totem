# Custom firmware code for this repo (Zephyr module, see zephyr/module.yml).
if(CONFIG_TOTEM_STATS)
  zephyr_library()
  zephyr_library_sources(src/totem_stats.c)
  zephyr_include_directories(${APPLICATION_SOURCE_DIR}/include)
endif()
