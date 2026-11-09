AGENTS.md — valkey-cli: a RESP learning demo in C
A small, from-scratch C client for learning RESP by connecting to a local Valkey server and showing the bytes sent and received. This is a local demo; simplicity beats performance, features and robustness.
Reference: upstream Valkey
Use upstream Valkey (github.com/valkey-io/valkey) as the source of truth. Before writing code, look at how Valkey does it, especially its RESP handling and its own valkey-cli, and follow its conventions for style, structure and RESP behaviour. The rules in this file go on top of Valkey's: where they're stricter (naming, size limits, simplicity), follow this file. Reimplement ideas in your own simple code. Don't copy Valkey code.
Scope and RESP guardrails
• Keep to RESP2. See README.md for current functionality and the planned feature specification.
• Don't build TLS, authentication, cluster mode, pipelining, RESP3, or command history and line editing.
• Send every command as an array of bulk strings: *<count>\r\n, then $<length>\r\n<bytes>\r\n for each argument.
• Read until a full reply has arrived, since one reply can come in over several reads.
• Comment the decoder generously. Above each reply type's code, show an example of its bytes on the wire.
Keep application source code and headers in src/, with a handful of small, focused modules.
File structure and readability
The code is written to be read and learned from. Clarity beats brevity everywhere: a longer, obvious version is always better than a short, clever one.
Inside every .c file, in this order
1. File comment: two or three lines on what the file does and where it fits, for example "Turns a reply's raw bytes into a respReply tree."
2. Includes: the file's own header first, then other project headers, then system headers.
3. Constants and macros: named values instead of magic numbers, such as READ_BUFFER_SIZE_BYTES.
4. Structs: types used only inside this file.
5. Static helpers: small private functions, each doing one thing.
6. Public functions: in the same order as the header lists them.
   Separate each group with a comment banner such as /* ===== Decoding helpers ===== */, so the layout is easy to scan.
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
   • Functions are lowerCamelCase with a module prefix: respEncodeCommand, respDecodeReply, connectionOpen.
   • Use the lifecycle verbs consistently: Create/Destroy for heap objects, Init/Deinit for structs the caller owns, Open/Close for sockets, Get/Set for fields.
   • No single-letter or very short variable names, loop counters included: argumentIndex, not i.
   • Say whether a number is a count, an index or a size, and give units: argumentCount, elementIndex, bufferSizeBytes, timeoutMilliseconds.
   • Types are lowerCamelCase typedefs: respReply. Constants are UPPER_SNAKE_CASE: DEFAULT_PORT.
   Code style
   • Keep dependencies out of this small demo.
   • 4-space indents, braces on the same line, /* */ comments.
   • Plain malloc and free are fine. Every create function has a matching destroy function.
   • Check return values of socket calls and print a clear error to stderr with strerror(errno).
   • Functions that can fail return 0 for success and -1 for failure.
   • Comments explain why, and anything about RESP that isn't obvious.
Agent workflow: build and smoke tests
• Do not create Git branches or Git commits.
• Don't commit build/ or the copied ./valkey-cli binary.
• Keep changes small.
• After every change, no matter how small, build with cmake -S . -B build && cmake --build build, then run tests/smoke.sh against a Valkey server already running on localhost. Don't skip this step.
• Smoke tests only; no unit tests. Add a smoke check for each new reply type or feature.
• If the build or any smoke check fails, fix it before doing anything else. Never call a task done while tests are failing.
• In your summary, show the smoke test result, say what changed, and explain any new RESP detail it shows.
