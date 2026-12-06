idf_component_register(
    SRCS
        "app_main.c"
        "sensor_grab.c"
        "halow.c"
	"I2C.c"
	"rtc_sync.c"
    INCLUDE_DIRS "."
)