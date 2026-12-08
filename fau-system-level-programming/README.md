# System-level Programming (FAU, 2024)

Exercises from FAU's *System-level Programming* course: C on Linux (POSIX) and bare-metal C on an AVR (ATmega) teaching board with LEDs, buttons, a potentiometer and a 7-segment display.

## `posix/` — Linux user space

| File | What it does |
|---|---|
| `mish.c` | Mini shell. Parses a command line, runs it with `fork()` + `execvp()`, supports background jobs with `&`, reaps them with `waitpid(WNOHANG)` from a `SIGCHLD` handler, and blocks `SIGCHLD` around foreground waits (`sigprocmask` / `sigsuspend`) to avoid races. |
| `printdir.c` | Walks a directory with `opendir` / `readdir` / `lstat` and sums the size of regular files. |
| `concat.c` | String length and concatenation without the standard library string functions. |

```bash
gcc -Wall -Wextra -o mish posix/mish.c && ./mish
```

## `avr/` — bare-metal firmware

| File | What it does |
|---|---|
| `traffic_light.c` | Traffic-light state machine. Button presses arrive as external interrupts (`INT0`, `INT1`); timing comes from a Timer0 overflow interrupt with a 1024 prescaler; the CPU sleeps (`sleep_cpu`) between interrupts; the remaining wait time is shown on the 7-segment display. |
| `library.c`, `game.c` | Own LED driver (on/off/toggle, bit mask, level bar) written directly against the port and data-direction registers (`PORTx`, `DDRx`), replacing the course library. |
| `snake.c` | Running-light "snake" on the LEDs; its length follows the potentiometer and its behavior the light sensor (both read through the ADC), with a button to interrupt the wait. |
| `led.c` | First blink exercise. |

The AVR programs build against the course's board library (`led.h`, `7seg.h`, `adc.h`, `button.h`), which is not included here.
