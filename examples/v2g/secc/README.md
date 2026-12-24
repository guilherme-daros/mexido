# Simulated ISO 15118-20 charger

A charger (SECC) in C++ that uses the codec in a real conversation. It answers discovery, accepts
one car at a time over TCP, and runs complete AC and DC sessions, one-way and bidirectional, in
scheduled and dynamic mode. The power hardware is simulated.

**Not a charger to connect a car to.** There is no TLS, although ISO 15118-20 requires it, no
Plug & Charge, no ISO 15118-2 or DIN 70121, no control pilot and no SLAC. Pausing and
renegotiation are refused.

## Charge JosEV's simulated car

Needs Docker and a checkout of [iso15118](https://github.com/EcoG-io/iso15118), which is only read.
From the root of this project:

```bash
examples/v2g/secc/josev/run.sh build/examples/v2g/secc <path to iso15118> dc_bpt
```

The car is `dc`, `dc_bpt`, `ac` or `ac_bpt`. Charger options can follow.

## Run it on its own

```bash
build/examples/v2g/secc eth0
```

| Option | Effect |
|---|---|
| `--dynamic` | Offer dynamic control first; most cars take the first offer |
| `--no-bpt` | Do not offer bidirectional charging |
| `--stop-after N` | The charger ends the session after N charge loops |
| `--once` | Exit after one session; the exit code tells whether it was completed |
| `--json` | Log every message as JSON |

Ctrl+C asks the car to stop; a second one ends at once.

## Code

| File | Contents |
|---|---|
| `session.cpp` | Which request may come when, and the answer to it. No networking |
| `charger.hpp` | The interface to the hardware, and the simulated one |
| `v2gtp.hpp` | The header in front of every message |
| `main.cpp` | Discovery, TCP, timeouts, command line |
| `session_test.cpp` | Complete sessions, every request at every wrong moment, wrong values, random messages |

Any refusal, unreadable message, timeout or lost connection switches the power off.
Voltage and current stay within the limits of both the charger and the car, whatever the car requests.
