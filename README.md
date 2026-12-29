# WildFireDetection

Open this repository root in PlatformIO. The root platformio.ini and CMakeLists.txt configure the ESP-IDF build.

- [firmware](firmware/) contains device code in src, headers in include, local libraries in lib and PlatformIO tests in test.
- [backend](backend/) handles ingestion and API requests.
- [frontend](frontend/) displays the map and event log.
- [database](database/) owns schema and migrations.
- [protocol](protocol/) holds shared message formats and API contracts.
- [docs](docs/) holds shared design and setup notes.
- [tests](tests/) holds integration tests and hardware checks.

See the [board setup guide](docs/board-setup.md).
