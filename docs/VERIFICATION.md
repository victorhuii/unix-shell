# Verification

`make test`: 6 integration tests passed. AddressSanitizer and UndefinedBehaviorSanitizer checks run the same real-OS suite. CI repeats regular builds on Linux/macOS and sanitizer checks on Linux.

Subprocess checks verify quoted/empty arguments, a 30,000-line pipeline, parent-versus-child cd state, ordered file redirections, stderr capture, restored builtin descriptors, invalid syntax and exit codes.

These are functional checks, not exhaustive conformance, fault-injection, throughput or Internet-hardening evidence.
