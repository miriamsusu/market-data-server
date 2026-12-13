# ticker-server

A small stock ticker server in C++20 for Linux. It keeps a price history per ticker
and answers queries over TCP and UDP, and broadcasts the latest prices over UDP.

## Build

```sh
cmake -S . -B build
cmake --build build
```

## Run

```sh
./build/server <port>
```

- **TCP** on `<port>`: one command per line (lines end with `\n`).
- **UDP** on `<port>`: one command per datagram.
- **UDP broadcast** on `<port + 1>`: every second, one `TICK <name> <last price>` message per ticker.

Try it with netcat:

```sh
nc localhost 5000
PUT AAPL 150
```

## Commands

| Command | Reply |
| --- | --- |
| `PUT <name> <price>` | `OK <number of tickers>` |
| `AVG <name>` | `OK <average> <number of prices>` |
| `HILO <name>` | `HIGHEST: <high> , LOWEST: <low>` |
| `LAST <n> <name>` | `OK <price> ...` (the newest `n` prices) |

An unknown ticker gives `NOTFOUND`; a malformed command gives `ERROR`.

## Tests

```sh
cd build && ctest --output-on-failure
```

The tests use GoogleTest, which CMake downloads on the first configure.
