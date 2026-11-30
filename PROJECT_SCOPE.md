# Scope and acceptance

A Unix shell built around a quote-aware lexer, pipeline parser, fork/exec and explicit file-descriptor wiring.

- Implement the core with POSIX C and the standard library; no framework/parser/compression dependency.
- Check real OS/network behavior, malformed inputs and resource boundaries.
- Run regular and address/undefined-behavior sanitizer builds.
- Document supported behavior and exclusions; independently runnable repo with CI and portfolio evidence.

Supports single/double quotes, backslash escapes, empty arguments, pipelines, <, >, >>, 2>, 2>>, and cd/pwd/exit builtins. Maximum 8,192-byte lines, 256 tokens, 16 stages and 63 arguments per command. No variable/command expansion, globbing, background jobs, job control, heredocs, &&/||, semicolon command lists, fd duplication syntax or full POSIX-shell compatibility. HOME is used only by cd with no argument; $HOME in a command is literal. Interactive parent ignores SIGINT/SIGQUIT while children restore defaults; no terminal process-group management.
