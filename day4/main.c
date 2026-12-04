#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int check(const char *s, size_t n, size_t k) {
  char *colors = malloc(k * sizeof(char));

  if (colors == NULL)
    return 0;

  memset(colors, '?', k);

  for (size_t i = 0; i < n; i++) {
    if (s[i] == '?')
      continue;

    size_t pos = i % k;

    if (colors[pos] == '?')
      colors[pos] = s[i];
    else if (colors[pos] != s[i]) {
      free(colors);
      return 0;
    }
  }

  free(colors);
  return 1;
}

size_t min_instructions(const char *s, size_t n) {
  for (size_t k = 1; k <= n; k++) {
    if (check(s, n, k))
      return k;
  }

  return n;
}

int main(int argc, char **argv) {
  const char *path = argc > 1 ? argv[1] : "input.txt";
  FILE *f = fopen(path, "r");
  if (f == NULL) {
    perror("fopen");
    return 1;
  }

  ssize_t nread = 0;
  size_t size = 0;
  char *line = NULL;

  long long total = 0;

  while ((nread = getline(&line, &size, f)) != -1) {
    if (line[nread - 1] == '\n')
      line[--nread] = '\0';

    if (nread == 0)
      continue;

    int result = min_instructions(line, nread);

    total += result;
  }

  printf("Total: %lld\n", total);

  rewind(f);
  total = 0;

  size_t len = 0;
  size_t capacity = 1024;
  char *barcode = malloc(capacity);

  if (barcode == NULL) {
    perror("malloc");
    fclose(f);
    return 1;
  }

  while ((nread = getline(&line, &size, f)) != -1) {
    while (nread > 0 && (line[nread - 1] == '\n' || line[nread - 1] == '\r')) {
      line[--nread] = '\0';
    }

    if (len + nread + 1 > capacity) {
      while (len + nread + 1 > capacity)
        capacity *= 2;

      char *tmp = realloc(barcode, capacity);

      if (tmp == NULL) {
        perror("realloc");
        free(barcode);
        free(line);
        fclose(f);
        return 1;
      }

      barcode = tmp;
    }

    memcpy(barcode + len, line, nread);
    len += nread;
  }

  barcode[len] = '\0';

  size_t result = min_instructions(barcode, len);
  printf("%zu\n", result);

  free(line);
  fclose(f);
  return 0;
}
