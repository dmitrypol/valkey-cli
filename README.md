# valkey-cli

A small C client for learning RESP by sending commands to a local Valkey server
and inspecting the bytes on the wire.

## Currently implemented

The client sends one `PING` command to `127.0.0.1:6379`, prints the RESP2
simple-string reply, and exits. It accepts `PING` and `--trace PING` only.

```sh
cmake -S . -B build && cmake --build build
./valkey-cli PING
./valkey-cli --trace PING
```

`PING` prints `PONG`. With `--trace`, the output is:

```text
>> *1\r\n$4\r\nPING\r\n
<< +PONG\r\n
PONG
```

The request is an array of one four-byte bulk string. The reply begins with
`+` and ends with CRLF. Reads continue through the complete simple-string reply,
even when TCP splits it across reads.

Run the smoke test against a Valkey server already running on localhost:6379:

```sh
sh tests/smoke.sh
```

## Planned feature specification

The following describes the intended scope; beyond the PING behavior above,
these features are not yet implemented.

- One-shot mode: `./valkey-cli SET foo bar` sends one command, prints its reply,
  and exits.
- Interactive mode: with no command, show a `127.0.0.1:6379>` prompt and read
  commands line by line until `quit`.
- Options: `-h <host>` (default `127.0.0.1`), `-p <port>` (default `6379`),
  and `--trace`.
- Trace raw requests and replies with carriage returns and newlines shown as
  literal `\r` and `\n`. For example, a planned SET exchange would show:

```text
>> *3\r\n$3\r\nSET\r\n$3\r\nfoo\r\n$3\r\nbar\r\n
<< +OK\r\n
```

Encode every command as an array of bulk strings: `*<count>\r\n`, followed by
`$<length>\r\n<bytes>\r\n` for each argument. Read until the complete reply
arrives, including bulk-string data and nested arrays that span multiple reads.

Support these RESP2 reply types and display formats:

| Reply type | Display |
| --- | --- |
| `+` simple string | Text as-is, such as `OK` |
| `-` error | `(error) ERR ...` |
| `:` integer | `(integer) 42` |
| `$` bulk string | `"bar"`; `$-1` prints `(nil)` |
| `*` array | Numbered lines such as `1) "a"`, with nested arrays indented; `*-1` prints `(nil)` |

TLS, authentication, cluster mode, pipelining, RESP3, command history, and line
editing are outside this demo's scope.
