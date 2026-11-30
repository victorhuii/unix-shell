#define _POSIX_C_SOURCE 200809L
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>
#define TOKENS 256
#define STAGES 16
#define ARGS 64
enum { WORD, PIPE, IN, OUT, APP, ERR, ERRAPP };
typedef struct {
  int type;
  char *word;
} Token;
typedef struct {
  int fd, flags;
  char *path;
} Redirect;
typedef struct {
  char *argv[ARGS];
  int argc;
  Redirect redir[64];
  int nr;
} Command;
static int lex(char *line, Token *tokens) {
  int n = 0;
  char *p = line;
  while (*p) {
    while (*p == ' ' || *p == '\t' || *p == '\n')
      p++;
    if (!*p)
      break;
    if (n == TOKENS)
      return -1;
    int type = -1, len = 1;
    if (*p == '|')
      type = PIPE;
    else if (*p == '<')
      type = IN;
    else if (*p == '>') {
      type = p[1] == '>' ? APP : OUT;
      len = type == APP ? 2 : 1;
    } else if (p[0] == '2' && p[1] == '>') {
      type = p[2] == '>' ? ERRAPP : ERR;
      len = type == ERRAPP ? 3 : 2;
    }
    if (type >= 0) {
      tokens[n++] = (Token){type, NULL};
      p += len;
      continue;
    }
    char word[8193];
    size_t size = 0;
    int quote = 0;
    while (*p) {
      char c = *p;
      if (!quote && (c == '&' || c == ';'))
        return -1;
      if (!quote && (c == ' ' || c == '\t' || c == '\n' || c == '|' ||
                     c == '<' || c == '>'))
        break;
      if (c == '\'' && quote != '"') {
        quote = quote == '\'' ? 0 : '\'';
        p++;
        continue;
      }
      if (c == '"' && quote != '\'') {
        quote = quote == '"' ? 0 : '"';
        p++;
        continue;
      }
      if (c == '\\' && quote != '\'') {
        if (!p[1])
          return -1;
        if (quote == '"' && !strchr("$`\"\\", p[1])) {
          if (size + 1 >= sizeof word)
            return -1;
          word[size++] = *p++;
          continue;
        }
        p++;
        c = *p;
      }
      if (size + 1 >= sizeof word)
        return -1;
      word[size++] = c;
      p++;
    }
    if (quote)
      return -1;
    word[size] = 0;
    char *copy = strdup(word);
    if (!copy)
      return -1;
    tokens[n++] = (Token){WORD, copy};
  }
  return n;
}
static int parse(Token *t, int n, Command *c) {
  int stage = 0;
  memset(c, 0, sizeof(Command) * STAGES);
  for (int i = 0; i < n; i++) {
    Command *cur = &c[stage];
    if (t[i].type == PIPE) {
      if (!cur->argc || stage + 1 == STAGES)
        return -1;
      stage++;
    } else if (t[i].type == WORD) {
      if (cur->argc >= ARGS - 1)
        return -1;
      cur->argv[cur->argc++] = t[i].word;
    } else {
      int type = t[i].type;
      if (i + 1 >= n || t[i + 1].type != WORD || cur->nr == 64)
        return -1;
      cur->redir[cur->nr++] = (Redirect){
          type == IN                      ? 0
          : type == ERR || type == ERRAPP ? 2
                                          : 1,
          type == IN
              ? O_RDONLY
              : O_WRONLY | O_CREAT |
                    ((type == APP || type == ERRAPP) ? O_APPEND : O_TRUNC),
          t[++i].word};
    }
  }
  return c[stage].argc ? stage + 1 : -1;
}
static int redirects(Command *c) {
  for (int i = 0; i < c->nr; i++) {
    Redirect *r = &c->redir[i];
    int fd = open(r->path, r->flags, 0666);
    if (fd < 0) {
      perror(r->path);
      return -1;
    }
    if (fd != r->fd) {
      if (dup2(fd, r->fd) < 0) {
        close(fd);
        return -1;
      }
      close(fd);
    }
  }
  return 0;
}
static int isbuiltin(Command *c) {
  return !strcmp(c->argv[0], "cd") || !strcmp(c->argv[0], "pwd") ||
         !strcmp(c->argv[0], "exit");
}
static int builtin(Command *c, int last, int *leave) {
  if (!strcmp(c->argv[0], "cd")) {
    if (c->argc > 2) {
      fprintf(stderr, "cd: too many arguments\n");
      return 1;
    }
    const char *path = c->argc == 2 ? c->argv[1] : getenv("HOME");
    if (!path) {
      fputs("cd: HOME is not set\n", stderr);
      return 1;
    }
    if (chdir(path)) {
      perror("cd");
      return 1;
    }
    return 0;
  }
  if (!strcmp(c->argv[0], "pwd")) {
    if (c->argc != 1) {
      fputs("pwd: arguments unsupported\n", stderr);
      return 1;
    }
    char *p = getcwd(NULL, 0);
    if (!p) {
      perror("pwd");
      return 1;
    }
    puts(p);
    free(p);
    return 0;
  }
  if (c->argc > 2) {
    fprintf(stderr, "exit: too many arguments\n");
    return 1;
  }
  int status = last;
  if (c->argc == 2) {
    char *end;
    errno = 0;
    long n = strtol(c->argv[1], &end, 10);
    if (errno || !*c->argv[1] || *end) {
      fprintf(stderr, "exit: numeric status required\n");
      *leave = 1;
      return 2;
    }
    status = (unsigned char)n;
  }
  *leave = 1;
  return status;
}
static int execute(Command *c, int stages, int last, int *leave) {
  fflush(NULL);
  if (stages == 1 && isbuiltin(c)) {
    int saved[3];
    for (int i = 0; i < 3; i++) {
      saved[i] = dup(i);
      if (saved[i] < 0) {
        while (i--)
          close(saved[i]);
        return 1;
      }
    }
    int result = redirects(c) ? 1 : builtin(c, last, leave);
    fflush(NULL);
    for (int i = 0; i < 3; i++) {
      dup2(saved[i], i);
      close(saved[i]);
    }
    return result;
  }
  pid_t pids[STAGES];
  int started = 0, previous = -1;
  for (int i = 0; i < stages; i++) {
    int pipefd[2] = {-1, -1};
    if (i + 1 < stages && pipe(pipefd)) {
      perror("pipe");
      goto failure;
    }
    pid_t pid = fork();
    if (pid < 0) {
      perror("fork");
      if (pipefd[0] >= 0) {
        close(pipefd[0]);
        close(pipefd[1]);
      }
      goto failure;
    }
    if (pid == 0) {
      signal(SIGINT, SIG_DFL);
      signal(SIGQUIT, SIG_DFL);
      signal(SIGPIPE, SIG_DFL);
      if (previous >= 0) {
        if (dup2(previous, 0) < 0)
          _exit(1);
        close(previous);
      }
      if (pipefd[1] >= 0) {
        close(pipefd[0]);
        if (dup2(pipefd[1], 1) < 0)
          _exit(1);
        close(pipefd[1]);
      }
      if (redirects(&c[i]))
        _exit(1);
      if (isbuiltin(&c[i])) {
        int child_leave = 0, result = builtin(&c[i], last, &child_leave);
        fflush(NULL);
        _exit(result);
      }
      execvp(c[i].argv[0], c[i].argv);
      int error = errno;
      perror(c[i].argv[0]);
      _exit(error == ENOENT ? 127 : 126);
    }
    pids[started++] = pid;
    if (previous >= 0)
      close(previous);
    if (pipefd[1] >= 0)
      close(pipefd[1]);
    previous = pipefd[0];
  }
  if (previous >= 0)
    close(previous);
  int result = 0;
  for (int i = 0; i < started; i++) {
    int status;
    while (waitpid(pids[i], &status, 0) < 0) {
      if (errno != EINTR)
        return 1;
    }
    if (i == started - 1)
      result = WIFEXITED(status) ? WEXITSTATUS(status) : 128 + WTERMSIG(status);
  }
  return result;
failure:
  if (previous >= 0)
    close(previous);
  for (int i = 0; i < started; i++) {
    int status;
    while (waitpid(pids[i], &status, 0) < 0 && errno == EINTR) {
    }
  }
  return 1;
}
int main(void) {
  int interactive = isatty(0), last = 0, leave = 0;
  /* Do not read script bytes ahead of a child that inherits descriptor zero. */
  setvbuf(stdin, NULL, _IONBF, 0);
  signal(SIGINT, SIG_IGN);
  signal(SIGQUIT, SIG_IGN);
  char line[8194];
  while (!leave) {
    if (interactive) {
      fputs("mini$ ", stdout);
      fflush(stdout);
    }
    if (!fgets(line, sizeof line, stdin))
      break;
    if (!strchr(line, '\n') && !feof(stdin)) {
      int ch;
      while ((ch = getchar()) != '\n' && ch != EOF) {
      }
      fprintf(stderr, "input line too long\n");
      last = 2;
      continue;
    }
    Token tokens[TOKENS] = {0};
    int n = lex(line, tokens);
    if (n < 0) {
      fprintf(stderr, "invalid tokens or unmatched quote\n");
      last = 2;
    } else if (n) {
      Command commands[STAGES];
      int stages = parse(tokens, n, commands);
      if (stages < 0) {
        fprintf(stderr, "invalid pipeline or redirection\n");
        last = 2;
      } else
        last = execute(commands, stages, last, &leave);
    }
    for (int i = 0; i < TOKENS; i++)
      free(tokens[i].word);
  }
  return last;
}
