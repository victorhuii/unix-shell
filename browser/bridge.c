
#define main native_main
#include "../src/shell.c"
#undef main
static unsigned char output[65536];
static size_t output_n;
static int overflow;
static void emit(const char *s) {
  size_t n = strlen(s);
  if (n > sizeof output - output_n - 1) {
    overflow = 1;
    return;
  }
  memcpy(output + output_n, s, n);
  output_n += n;
  output[output_n] = 0;
}
static void quoted(const char *s) {
  emit("\"");
  for (; *s; s++) {
    char b[8];
    unsigned char c = (unsigned char)*s;
    if (c == '"' || c == '\\') {
      b[0] = '\\';
      b[1] = (char)c;
      b[2] = 0;
    } else if (c < 32)
      snprintf(b, sizeof b, "\\u%04x", c);
    else {
      b[0] = (char)c;
      b[1] = 0;
    }
    emit(b);
  }
  emit("\"");
}
int lab_run(const unsigned char *p, int n, int fragment) {
  (void)fragment;
  output_n = 0;
  overflow = 0;
  if (n < 0 || n > 8192 || memchr(p, 0, (size_t)n))
    return -1;
  char line[8193];
  memcpy(line, p, (size_t)n);
  line[n] = 0;
  Token ts[TOKENS] = {0};
  Command cs[STAGES];
  int count = lex(line, ts), stages = count > 0 ? parse(ts, count, cs) : 0;
  int result = -1;
  if (count >= 0 && stages >= 0) {
    emit("{\"commands\":[");
    for (int i = 0; i < stages; i++) {
      if (i)
        emit(",");
      emit("{\"argv\":[");
      for (int j = 0; j < cs[i].argc; j++) {
        if (j)
          emit(",");
        quoted(cs[i].argv[j]);
      }
      emit("],\"redirections\":[");
      for (int j = 0; j < cs[i].nr; j++) {
        if (j)
          emit(",");
        Redirect *r = &cs[i].redir[j];
        char b[48];
        snprintf(b, sizeof b, "{\"fd\":%d,\"mode\":", r->fd);
        emit(b);
        quoted(r->flags == O_RDONLY  ? "read"
               : r->flags & O_APPEND ? "append"
                                     : "write");
        emit(",\"path\":");
        quoted(r->path);
        emit("}");
      }
      emit("]}");
    }
    emit("]}");
    result = overflow ? -1 : (int)output_n;
  }
  for (int i = 0; i < TOKENS; i++)
    free(ts[i].word);
  return result;
}
unsigned char *lab_output(void) { return output; }
