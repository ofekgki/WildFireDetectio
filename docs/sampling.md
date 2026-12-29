# Node identity and sampling

The node ID is the six-byte factory base MAC from eFuse, rendered as 12 uppercase hexadecimal digits in byte order. Preserve leading zeros. Copy sample.origin unchanged on forwarding. If two physical units report the same ID, block registration of the second unit and verify the hardware inventory before deployment.

SAMPLE_PERIOD_MS in platformio.ini defaults to 5000 ms. Rebuild after editing. The scheduler accepts 2000–3600000 ms. Respect the sensor's minimum conversion interval as well. The first attempt follows a 1.1 second startup delay. A dedicated FreeRTOS task overwrites a single queue slot so a slow consumer never blocks the producer. sampling_take_latest consumes the newest attempt without waiting. A slow consumer can miss samples. The heartbeat runs separately every two seconds, so console lines can lag collection.

ESP_OK means the frame decoded. If out_of_range is set, the OLED replaces the node header with OUT OF RANGE and the serial log flags the values. Treat these readings as unverified. Failed frames still show SENSOR ERROR. The DHT11 adapter checks pulse lengths, checksum and the classic 0–50 C and 20–90 %RH ranges. Failed initialization is retried each period.

## Bench checks

1. Log each of three board IDs across three resets. Verify stability and uniqueness.
2. With the driver installed, compare readings with a reference thermometer and hygrometer. Measure acquisition intervals in the sampling task, independently of log timing.
3. Disconnect the sensor and verify invalid status without stale values. Reconnect and check recovery.
4. During LoRa integration, verify reception continues during acquisition and packets retain the original node ID.

## DHT11 wiring and host test

With power off, connect DATA to GPIO4 and GND to GND. Use 3V3 for VCC only with a sensor rated for 3.3 V. Use a 4.7 kOhm pull-up from DATA to 3V3 if absent on the module. Never pull the ESP32 data line up to 5 V. Follow the module labels, leaving NC disconnected. GPIO4 cannot simultaneously serve as an external I2C clock.

Run from the repository root:

    cc -std=c11 -Wall -Wextra tests/dht11_test.c -o /tmp/dht11_test && /tmp/dht11_test

These vectors test decoding only. Verify timing, disconnect handling and recovery on the board.
