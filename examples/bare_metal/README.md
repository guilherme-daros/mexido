# Message classes on a microcontroller

```bash
examples/bare_metal/run.sh build/mexido
```

This generates classes, links them into firmware without operating system, heap or exceptions, runs
that on emulated boards and prints what it needs. It takes `arm-none-eabi-g++` and QEMU; without
QEMU on the system it uses a Docker image.

| Firmware | Board | What it does |
|---|---|---|
| `library_m0` | micro:bit, Cortex-M0, 256 KB flash, 16 KB RAM | Two messages of `tests/library`, compared with the bytes of EXIficient |
| `library_m4` | MPS2 AN386, Cortex-M4 | The same |
| `compressed_m0` | micro:bit | Reads a compressed catalogue of 12 items, writes it and reads it again |
| `v2g_dc_m4` | MPS2 AN386, Cortex-M4 | Decodes and encodes the 30 messages of a DC charging session with ISO 15118-20 |

The flash figure is the whole program with its small test harness, but without the recorded
messages. The stack is painted before each call and inspected afterwards. QEMU does not emulate
timing, so there are no figures for speed.

| File | Contents |
|---|---|
| `library.cpp`, `compressed.cpp`, `v2g.cpp` | The programs |
| `board.cpp` | Startup code, output through semihosting, stack measurement |
| `link.ld` | Memory layout. Refuses constructors that would have to run before `main` |
