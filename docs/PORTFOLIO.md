# Mini Unix Shell

A Unix shell built around a quote-aware lexer, pipeline parser, fork/exec and explicit file-descriptor wiring.

## Website copy

Lexing versus parsing, argv construction, process creation, descriptor inheritance, concurrent pipelines, redirection ordering, builtin parent state and exit statuses. The project exposes operating-system and wire-format behavior directly rather than delegating it to a framework.

## Implementation contributions

- Separate typed tokens and pipeline parsing: Preserve quoted operators and empty argv entries
- Launch every stage before waiting: Allow producers to fill a pipe while consumers run
- Parent builtins with descriptor save/restore: Make cd affect subsequent commands and keep redirected builtins from stealing shell output

## Resume evidence

- Built a standalone C infrastructure tool with 7 real-OS integration checks, bounded inputs and explicit failure handling.
- Implemented and tested pipeline and ordered redirections and dup2 and execvp with documented limits.

[Captured run](demo.txt) · [Verification](VERIFICATION.md) · [Generated result figure](assets/verification.svg). This figure summarizes test evidence; it is not a browser screenshot or performance benchmark.

## Live browser lab

[Try it](https://unix-shell.pages.dev) · [Proof](PROOF.md) · [Browser screenshot](assets/browser-demo.png)

Runs the actual C lexer/parser and displays argv, pipeline stages and ordered file-descriptor redirections. It deliberately does not execute commands or emulate fork/exec.

The WebAssembly bridge includes the native source directly to keep parser and algorithm behavior shared. Plain HTML/CSS and one worker avoid framework overhead; separate native and browser checks make the runtime boundary reviewable.
