# LinkHandoff

[![Check](https://github.com/JesleenAhd/esp32-wifi-gsm-failover/actions/workflows/check.yml/badge.svg)](https://github.com/JesleenAhd/esp32-wifi-gsm-failover/actions/workflows/check.yml) · [Latest release](https://github.com/JesleenAhd/esp32-wifi-gsm-failover/releases/latest) · [MIT license](LICENSE)

ESP32 Wi-Fi and cellular failover with health probes, recovery delays and a TinyGSM example.

Choose the transport for the next connection when Wi-Fi is intermittent. The selector takes **two fresh probe results** at each decision and keeps its state in a small C++11 object. It runs without a modem, an RTOS or a network stack.

## Try a simulated outage

Download the release source ZIP and use **Sketch → Include Library → Add .ZIP Library** in Arduino IDE. With the ESP32 board package installed, open [TraceReplay](examples/TraceReplay/TraceReplay.ino). It prints the following simulated timeline at 115200 baud. Cellular succeeds at every sample.

| Virtual time | Wi-Fi probe | Selected link |
| --- | --- | --- |
| 0 s | Pass | Offline during warm-up |
| 5 s | Pass | Wi-Fi |
| 10 s | Fail | Wi-Fi |
| 15 s | Fail | Cellular |
| 20, 25, 30 s | Pass | Cellular during recovery |
| 35 s | Pass | Wi-Fi |

## Integrate

```cpp
#include <LinkHandoff.h>

handoff::Selector routes({2, 2, 15000, 10000});
handoff::Link decide(uint32_t now, bool wifiOk, bool cellularOk) {
  return routes.sample(now, wifiOk, cellularOk);
}
```

Call once per completed pair of probes. Use the result to open a **new** connection on Wi-Fi or cellular. On Offline, buffer or defer the work. Applications own socket creation, retries, message deduplication and TLS. Existing TCP sessions cannot migrate between interfaces.

| Policy field in order | Default | Meaning |
| --- | ---: | --- |
| failures | 3 | Consecutive failures until the active link goes down |
| successes | 2 | Consecutive passes to qualify a link |
| returnDelayMs | 30000 | Continuous Wi-Fi recovery before leaving healthy cellular |
| maxGapMs | 15000 | A longer gap between samples clears stale health |

Wi-Fi wins an initial tie. When the active link fails, a healthy alternative with a fresh success is eligible immediately. A failed Wi-Fi probe restarts the recovery window. Use `current()` for the last decision and `reset()` after sleep. Invalid policies yield Offline. Thresholds and the maximum gap must be positive, and both time fields must be below 2³¹ ms.

## ESP32 + SIM800 example

[DualUplink](examples/DualUplink/DualUplink.ino) uses TinyGSM 0.12.0 and the ESP32 WiFi library. Install TinyGSM through Library Manager. Use a SIM with 2G data coverage and a compatible, separately powered modem board. Follow its supply and logic-level requirements. GPIO 16 receives modem TX and GPIO 17 drives modem RX through appropriate level translation. The example assumes 9600 baud and a common logic ground.

Copy [secrets.example.h](examples/DualUplink/secrets.example.h) to `secrets.h` in that sketch directory. Configure a TCP service you operate, the APN and local Wi-Fi details. Keep the filled file private. The example remains idle with empty settings.

Both interfaces are probed even when Wi-Fi works. **Cellular usage can incur charges.** A TCP connect measures reachability only. For end-to-end health, supply a validated application response. TinyGSM operations can block, so isolate probing from time-critical work and choose a maximum gap that accommodates it.

## Build and test

The host tests need a C++11 compiler. From the repository root on Linux or macOS, run

```sh
g++ -std=c++11 -Wall -Wextra -Werror -pedantic -Isrc tests/test.cpp -o /tmp/check
/tmp/check
```

GitHub Actions runs the host tests and builds the sketches for the generic ESP32 board. Compilation and simulated tests do not validate a physical installation.

## Contributing

[Contribution guide](CONTRIBUTING.md) · [Report a bug](https://github.com/JesleenAhd/esp32-wifi-gsm-failover/issues/new) · [MIT license](LICENSE)
