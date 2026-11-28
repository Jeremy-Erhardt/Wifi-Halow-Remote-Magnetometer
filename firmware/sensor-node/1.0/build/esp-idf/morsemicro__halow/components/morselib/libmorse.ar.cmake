execute_process(
        COMMAND "C:/Espressif/tools/xtensa-esp-elf/esp-14.2.0_20260121/xtensa-esp-elf/bin/xtensa-esp32s3-elf-ar" -M
        INPUT_FILE "C:/Computer-Software/GitProject/Wifi-Halow-Remote-Magnetometer/firmware/sensor-node/1.0/build/esp-idf/morsemicro__halow/components/morselib/libmorse.ar"
        WORKING_DIRECTORY "C:/Computer-Software/GitProject/Wifi-Halow-Remote-Magnetometer/firmware/sensor-node/1.0/build/esp-idf/morsemicro__halow/components/morselib"
        RESULT_VARIABLE result
    )
    if(NOT result EQUAL 0)
        message(FATAL_ERROR "ar -M failed with exit code 0")
    endif()