# Contributing

`make test` plays a thousand shifts in less than a second.

- `reactor.c` is the game, `main.c` the screen. The game knows nothing about the screen.
- **A new trouble:** add it to `enum trouble`, give it words, and one effect in `reactor_step`. The calm player in the tests must still survive at least 90 % of the shifts.
- Only the C library, on Linux, macOS and Windows.
