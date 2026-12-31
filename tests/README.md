# Local checks

Build the ELECROW firmware with `pio run -e elecrow-7inch`. The native C++ tests use the ArduinoJson dependency from that build.

```sh
c++ -std=c++17 -I include -I .pio/libdeps/elecrow-7inch/ArduinoJson/src tests/weather_validation_test.cpp -o /tmp/weather-validation
/tmp/weather-validation
c++ -std=c++17 -I include -I .pio/libdeps/elecrow-7inch/ArduinoJson/src tests/device_settings_test.cpp -o /tmp/weather-settings
/tmp/weather-settings
```

See the [runbook](../RUNBOOK.md) for panel and touch diagnostics, and [STATUS.md](../STATUS.md) for known test results and outstanding hardware checks.
