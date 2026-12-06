Wi-Fi HaLow Remote Magnetometer
 
This is our computer engineering capstone project at the University of Scranton. We're building a remote sensor node that collects magnetic field and temperature readings and sends them to a gateway over Wi-Fi HaLow. The goal is to run the node outdoors on solar and battery power, where a wired connection or regular Wi-Fi would be difficult to use.

The project is still in progress. We've gotten the sensors reading and established communication between the two devices, with the gateway receiving the same values that the sensor node sends. Right now, we're working on timekeeping and reliability before moving into outdoor range and power testing.
How it works
The remote node uses a XIAO ESP32S3 to read an RM3100 magnetometer and an MCP9808 temperature sensor over I²C. The ESP32 communicates with the HaLow HAT over SPI, connects to the gateway's access point, and sends the readings as JSON over UDP. The gateway prints the received data to its serial monitor.

The current loop takes a reading, sends it, and waits five seconds before starting again. That delay is for bench testing. We're considering sampling once a minute and sending a batch every ten minutes once storage and recovery are in place.
Hardware
The setup uses two XIAO ESP32S3 boards and two Seeed Wi-Fi HaLow HATs with MM6108-based FGH100M-H modules. The remote node also has:
- An RM3100 magnetometer for three-axis magnetic readings.
- An MCP9808 temperature sensor.
- A DS3231 RTC for keeping time.
The outdoor power system will use a solar panel, charge controller, battery, and regulated 5 V supply. Enclosure assembly and outdoor testing are still ahead.
Connections
These are ESP32 GPIO numbers, as configured in the current firmware.
Connection	GPIO
I²C SDA	5
I²C SCL	6
HaLow RESET_N	1
HaLow SPI clock	7
HaLow SPI MOSI	9
HaLow SPI MISO	8
HaLow SPI chip select	4
HaLow SPI interrupt	3


The I²C bus runs at 100 kHz. The RM3100 uses address 0x20, the MCP9808 uses 0x18, and the DS3231 uses 0x68.

The radio configuration also lists WAKE on GPIO 2 and BUSY on GPIO 5. The included driver only uses those signals when HaLow power saving is enabled. Power saving is disabled in this build, so BUSY is inactive in the driver. Check those assignments again before enabling it.
Finding the code
The main sensor-node project is in [](firmware/sensor-node/1.0/), and the gateway project is in [](firmware/gateway/1.0/).

In the sensor-node main folder, app_main.c runs the acquisition and transmission loop. sensor_grab.c handles the sensors, I2C.c provides the bus and register helpers, halow.c handles the connection and UDP sending, and rtc_sync.c handles the external clock. Each has a matching header where applicable.

Earlier experiments and radio examples are kept in [](test_firmware/). The sensor datasheets are in [](doc/Magnetometer/).
Building and running
The firmware is written in C using ESP-IDF. Both projects record ESP-IDF 5.5.6, target esp32s3, and use morsemicro/halow version 2.11.2-esp32-2. The HaLow component requires ESP-IDF >=5.4.4,<6.0; using the recorded version is the starting point for reproducing this setup.

Clone the repository, then open an ESP-IDF terminal:
git clone https://github.com/Jeremy-Erhardt/Wifi-Halow-Remote-Magnetometer.git
cd Wifi-Halow-Remote-Magnetometer
idf.py --version
Before building, match the SSID and passphrase in the gateway's main/gateway.h and the sensor node's main/halow.h. The current SSID is HALOW, and both devices use SAE with the configured passphrase. The gateway allows one station and uses channel 44, operating class 4.

The sensor node sends to 192.168.12.1 on UDP port 12345. Check that this is the gateway's actual address and update UDP_IP if needed. Setting that destination in the sender does not assign the gateway an IP address. The current gateway application has no explicit AP address or DHCP-server setup, and the included HaLow wrapper creates a station-style network interface.

Both projects already have an sdkconfig for the ESP32S3, MM6108, bcf_fgh100mhaamd.bin, and the US country setting. Review the radio configuration in menuconfig for your hardware and region.

From the repository root, build and flash the gateway:
cd firmware/gateway/1.0
idf.py menuconfig
idf.py build
idf.py -p COM_GATEWAY flash monitor
In a second ESP-IDF terminal, start from the repository root and build the sensor node:
cd firmware/sensor-node/1.0
idf.py menuconfig
idf.py build
idf.py -p COM_SENSOR flash monitor
Replace the port names with your actual ports, such as COM5 on Windows or /dev/ttyACM0 on Linux. The HaLow dependency is declared in each project's main/idf_component.yml.

Start the gateway first, then the sensor node. Watch both monitors for sensor detection, connection status, and received packets. Use Ctrl+] to exit the monitor.
A couple of things to check during testing
TEST_ACTIVE is currently true in sensor_grab.c. If either sensor is missing at startup, the node enters test mode and returns zeros for all readings. Set it to false when checking the real sensors, and watch the initialization logs; the application does not stop automatically on every sensor error.

The RTC is also using a temporary test setup. At startup, rtc_boot_sync() calls rtc_set_time(), which attempts to write December 2, 2026, at 00:56:00 UTC before reading the clock back into the ESP32. The values in the code differ from the example time in its comment. For retained timekeeping, the clock needs to be set once and the unconditional startup write removed or made conditional. RTC errors are logged, and the application continues. Timestamps have not been added to the transmitted data yet.
Data format
Each UDP packet contains a JSON object like this:
{"mag_x_raw":12345,"mag_y_raw":-6789,"mag_z_raw":2345,"temperature_C":22.5}
These are example values. The three magnetic readings are signed raw counts from the RM3100, and temperature is in degrees Celsius. The gateway currently prints the JSON as text.

The sending code does not yet wait for an acknowledgment or save unsent data. Recovery from a dropped connection and persistent buffering are part of the next stage.
What's next
- Finish timekeeping and add timestamps to the readings.
- Improve error handling and reconnection.
- Save unsent measurements and send them after the connection returns.
- Separate sensor sampling from batch uploads.
- Add gateway forwarding and complete the outdoor power system.
- Test range, packet loss, throughput, latency, and power consumption.
We're aiming for a direct link of about 3 km through a vegetated area. That is a design target; outdoor range and battery runtime still need to be measured.
