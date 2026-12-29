# Heltec WiFi LoRa 32 V4 smoke test

Install PlatformIO Core or the PlatformIO IDE extension. Run these commands in a PlatformIO terminal at the repository root. The first build downloads the toolchain and ESP-IDF.

```sh
pio run -t clean
pio run
pio device list
```

Connect one board with a USB data cable. Verify its port by comparing the device list before and after connection. Replace PORT with that path. Uploading replaces the application on the selected board.

```sh
pio run -t upload --upload-port PORT
pio device monitor --port PORT --baud 115200
```

Press reset with the monitor open. Check for the Heltec WiFi LoRa 32 V4 startup line with esp32s3, core count and revision, then at least three Heartbeat entries spaced two seconds apart. Save the output with the board identifier in the test record. This test exercises boot and logging only.
