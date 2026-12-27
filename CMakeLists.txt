if(CONFIG_INPUT_LALAPAD_PINNACLE)
  zephyr_library()
  zephyr_library_sources(drivers/input/lalapad_pinnacle.c)
endif()

target_sources_ifdef(CONFIG_LALAPAD_PINNACLE_IDLE_SLEEPER app PRIVATE drivers/input/lalapad_pinnacle_idle_sleeper.c)

target_sources_ifdef(CONFIG_LALAPAD_TRACKPAD_SETTINGS app PRIVATE src/lalapad_trackpad_settings.c)
