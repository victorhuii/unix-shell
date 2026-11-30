# Mini Unix Shell

A Unix shell built around a quote-aware lexer, pipeline parser, fork/exec and explicit file-descriptor wiring.

[Architecture](docs/ARCHITECTURE.md) · [Design choices](docs/DECISIONS.md) · [Portfolio](docs/PORTFOLIO.md) · [Captured demo](docs/demo.txt)

[Live browser lab](https://unix-shell.pages.dev) · [Proof and screenshots](docs/PROOF.md) · [Deployment](docs/DEPLOYMENT.md)

![Actual Chrome screenshot of the live C/WebAssembly lab](docs/assets/browser-demo.png)

Runs the actual C lexer/parser and displays argv, pipeline stages and ordered file-descriptor redirections. It deliberately does not execute commands or emulate fork/exec.

## Build and run

Requires a C11 compiler, Make, POSIX sockets/process APIs, and Python 3 for checks. macOS and Linux are targeted. No third-party runtime packages.

```sh
make
./build/shell
make test
```

Interactive input displays `mini$`; scripts can be piped to stdin. External commands resolve through PATH.

## Concepts

Lexing versus parsing, argv construction, process creation, descriptor inheritance, concurrent pipelines, redirection ordering, builtin parent state and exit statuses.

## Supported scope and limits

Supports single/double quotes, backslash escapes, empty arguments, pipelines, <, >, >>, 2>, 2>>, and cd/pwd/exit builtins. Maximum 8,192-byte lines, 256 tokens, 16 stages and 63 arguments per command. No variable/command expansion, globbing, background jobs, job control, heredocs, &&/||, semicolon command lists, fd duplication syntax or full POSIX-shell compatibility. HOME is used only by cd with no argument; $HOME in a command is literal. Interactive parent ignores SIGINT/SIGQUIT while children restore defaults; no terminal process-group management.

## Verification

7 integration tests pass using real sockets/processes. Independent decoding/client behavior and failure cases are described in [verification](docs/VERIFICATION.md). No benchmark or production deployment is claimed.

## References and attribution

Original implementation for this project; protocol and operating-system semantics follow these primary references:

- [POSIX shell language](https://pubs.opengroup.org/onlinepubs/9799919799/utilities/V3_chap02.html)
- [fork](https://pubs.opengroup.org/onlinepubs/9799919799/functions/fork.html)
- [dup2](https://pubs.opengroup.org/onlinepubs/9799919799/functions/dup2.html)

MIT-licensed code. No upstream server, cache or shell implementation was copied. The native executable requires POSIX APIs; the linked Cloudflare lab runs its C core through WebAssembly with the scope described above.
