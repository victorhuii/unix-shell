# Design choices

| Choice | Reason | Tradeoff |
| --- | --- | --- |
| Separate typed tokens and pipeline parsing | Preserve quoted operators and empty argv entries | Deliberately small grammar rather than a POSIX language implementation. |
| Launch every stage before waiting | Allow producers to fill a pipe while consumers run | All unused pipe ends must be closed to avoid hidden writers and deadlocks. |
| Parent builtins with descriptor save/restore | Make cd affect subsequent commands and keep redirected builtins from stealing shell output | Builtins inside a pipeline operate only in child processes. |

## Live browser lab

[Try it](https://unix-shell.pages.dev) · [Proof](PROOF.md) · [Browser screenshot](assets/browser-demo.png)

Runs the actual C lexer/parser and displays argv, pipeline stages and ordered file-descriptor redirections. It deliberately does not execute commands or emulate fork/exec.

The WebAssembly bridge includes the native source directly to keep parser and algorithm behavior shared. Plain HTML/CSS and one worker avoid framework overhead; separate native and browser checks make the runtime boundary reviewable.
