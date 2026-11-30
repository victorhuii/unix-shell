# Architecture

```mermaid
flowchart TD
  n0["Bounded command line"]
  n1["Quote-aware tokens"]
  n2["Pipeline and ordered redirections"]
  n3["fork and pipe"]
  n4["dup2 and execvp"]
  n5["Close unused descriptors and waitpid"]
  n0 --> n1
  n1 --> n2
  n2 --> n3
  n3 --> n4
  n4 --> n5
```

Lexing versus parsing, argv construction, process creation, descriptor inheritance, concurrent pipelines, redirection ordering, builtin parent state and exit statuses.

The implementation lives in `src/`; integration checks are in `tests/`. The HTTP gzip bitstream is separated into `src/gzip.c`; the cache and shell keep their small state machines in one source module each. See the README for bounds and unsupported behavior.

## Live browser lab

[Try it](https://unix-shell.pages.dev) · [Proof](PROOF.md) · [Browser screenshot](assets/browser-demo.png)

Runs the actual C lexer/parser and displays argv, pipeline stages and ordered file-descriptor redirections. It deliberately does not execute commands or emulate fork/exec.

The WebAssembly bridge includes the native source directly to keep parser and algorithm behavior shared. Plain HTML/CSS and one worker avoid framework overhead; separate native and browser checks make the runtime boundary reviewable.
