AGENTS.md — valkey-cli: a RESP learning demo in C
This project is a small, from-scratch C client called valkey-cli. Its only purpose is to help me understand the RESP protocol by connecting to a real local Valkey server and sending commands. It's a local demo, not production code. Keep everything simple and easy to read.
Reference: upstream Valkey
Use upstream Valkey (github.com/valkey-io/valkey) as the source of truth. Before writing code, look at how Valkey does it, especially its RESP handling and its own valkey-cli, and follow its conventions for style, structure and RESP behaviour. The rules in this file go on top of Valkey's: where they're stricter (naming, size limits, simplicity), follow this file. Reimplement ideas in your own simple code. Don't copy Valkey code.
Goals
• Show exactly what goes over the wire: the bytes sent and the bytes received.
• Keep the code short and readable, so I can follow every step of encoding and parsing.
• Simplicity beats performance, features and robustness.
What to build
• One-shot mode: ./valkey-cli SET foo bar sends one command, prints the reply and exits.
• Interactive mode: with no command, show a 127.0.0.1:6379> prompt and read commands line by line until quit.
• Options: -h <host> (default 127.0.0.1), -p <port> (default 6379) and --trace.
• --trace prints the raw request and reply with \r\n shown visibly, for example:
>> *3\r\n$3\r\nSET\r\n$3\r\nfoo\r\n$3\r\nbar\r\n
<< +OK\r\n
• Don't build: TLS, authentication, cluster mode, pipelining, RESP3, or command history and line editing.
RESP rules to implement
• Send every command as an array of bulk strings: *<count>\r\n, then $<length>\r\n<bytes>\r\n for each argument.
• Parse these RESP2 reply types:
◦ + simple string, printed as-is: OK
◦ - error: (error) ERR ...
◦ : integer: (integer) 42
◦ $ bulk string: "bar", with $-1 printed as (nil)
◦ * array: numbered lines like 1) "a", nested arrays indented; *-1 printed as (nil)
• Read until a full reply has arrived, since one reply can come in over several reads.
• Comment the parser generously. Above each reply type's code, show an example of its bytes on the wire.
Files
Create all application source code and headers in the src/ directory.
Keep it to a handful of files:
• src/main.c: parses options, then runs one-shot or interactive mode.
• src/connection.c / src/connection.h: open the TCP socket, send all bytes, read bytes, close.
• src/resp.c / src/resp.h: encode a command, parse a reply into a respReply, print a reply, destroy a reply.
• src/trace.c / src/trace.h: print raw bytes with \r and \n made visible.
• CMakeLists.txt and tests/smoke.sh.
File structure and readability
The code is written to be read and learned from. Clarity beats brevity everywhere: a longer, obvious version is always better than a short, clever one.
Inside every .c file, in this order
1. File comment: two or three lines on what the file does and where it fits, for example "Turns a reply's raw bytes into a respReply tree."
2. Includes: the file's own header first, then other project headers, then system headers.
3. Constants and macros: named values instead of magic numbers, such as READ_BUFFER_SIZE_BYTES.
4. Structs: types used only inside this file.
5. Static helpers: small private functions, each doing one thing.
6. Public functions: in the same order as the header lists them.
   Separate each group with a comment banner such as /* ===== Parsing helpers ===== */, so the layout is easy to scan.
   Inside every .h file, in this order
1. An include guard, for example VALKEY_CLI_RESP_H.
2. Only the includes the header needs.
3. Public constants.
4. Public types.
5. Public function prototypes, each with a one-line comment.
6. #endif.
   Writing readable functions
   • Each function does one thing, and its name says what. Keep every function under 25 lines and every file under 500 lines. Split them when they grow.
   • Put a short comment above every function saying what it does, what it returns, and who frees anything it allocates.
   • Return early on errors rather than nesting deeply. Keep nesting to about three levels.
   • One statement per line. No chained assignments or clever pointer tricks.
   • Write out steps that show how RESP works, even when a shortcut exists, so the reader can follow each byte.
   • Use blank lines to separate the logical steps inside a function, with a short comment over each step when it helps.
   Naming
   Clarity beats brevity.
   • Functions are lowerCamelCase with a module prefix: respEncodeCommand, respParseReply, connectionOpen.
   • Use the lifecycle verbs consistently: Create/Destroy for heap objects, Init/Deinit for structs the caller owns, Open/Close for sockets, Get/Set for fields.
   • No single-letter or very short variable names, loop counters included: argumentIndex, not i.
   • Say whether a number is a count, an index or a size, and give units: argumentCount, elementIndex, bufferSizeBytes, timeoutMilliseconds.
   • Types are lowerCamelCase typedefs: respReply. Constants are UPPER_SNAKE_CASE: DEFAULT_PORT.
   Code style
   • C11 with POSIX sockets. Standard library only, no dependencies.
   • 4-space indents, braces on the same line, /* */ comments.
   • Plain malloc and free are fine. Every create function has a matching destroy function.
   • Check return values of socket calls and print a clear error to stderr with strerror(errno).
   • Functions that can fail return 0 for success and -1 for failure.
   • Comments explain why, and anything about RESP that isn't obvious.
   Build with CMake
   • CMakeLists.txt uses CMake 3.16 or newer, project(valkey-cli LANGUAGES C) and C11.
   • add_executable(valkey-cli ...) with every source file listed explicitly.
   • Warnings on: -Wall -Wextra.
   • After each build, copy the binary to the project root so it runs as ./valkey-cli:
   add_custom_command(TARGET valkey-cli POST_BUILD
   COMMAND ${CMAKE_COMMAND} -E copy $<TARGET_FILE:valkey-cli> ${CMAKE_SOURCE_DIR}/valkey-cli)
   • Build with cmake -S . -B build && cmake --build build. Don't commit build/ or the copied binary.
   Testing: smoke test only
   No unit tests. One script, tests/smoke.sh, runs ./valkey-cli against a Valkey server already running on localhost and checks the output. Add a line to it for each new reply type or feature.
   #!/bin/sh
# Smoke test: needs a Valkey server running on localhost.
CLI=./valkey-cli
PORT=${PORT:-6379}
fail=0

check() { # usage: check <expected output> <command args...>
expected="$1"; shift
actual=$($CLI -p "$PORT" "$@" 2>&1)
if [ "$actual" = "$expected" ]; then echo "ok:   $*"
else echo "FAIL: $*  expected [$expected] got [$actual]"; fail=1; fi
}

check "PONG"          PING
check "OK"            SET smoke:key bar
check '"bar"'         GET smoke:key
check "(nil)"         GET smoke:missing
check "(integer) 1"   DEL smoke:key

exit $fail
Agent workflow
• Do not create Git branches.
• Do not create Git commits.
1. Keep changes small and the code readable. When in doubt, choose the simpler version.
2. After every change, no matter how small, rebuild and run tests/smoke.sh against the local server. Don't skip this step.
3. If the build or any smoke check fails, fix it before doing anything else. Never call a task done while tests are failing.
4. In your summary, show the smoke test result, say what changed, and explain any new RESP detail it shows.
