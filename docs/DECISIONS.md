# Design choices

| Choice | Reason | Tradeoff |
| --- | --- | --- |
| Separate typed tokens and pipeline parsing | Preserve quoted operators and empty argv entries | Deliberately small grammar rather than a POSIX language implementation. |
| Launch every stage before waiting | Allow producers to fill a pipe while consumers run | All unused pipe ends must be closed to avoid hidden writers and deadlocks. |
| Parent builtins with descriptor save/restore | Make cd affect subsequent commands and keep redirected builtins from stealing shell output | Builtins inside a pipeline operate only in child processes. |
