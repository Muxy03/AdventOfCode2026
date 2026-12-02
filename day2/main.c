#include <stdio.h>
#include <stdlib.h>

typedef enum { r = 0, o = 1, y = 2, g = 3, b = 4, v = 5 } Color;

Color get_color(char c) {
  switch (c) {
  case 'r':
    return r;
  case 'o':
    return o;
  case 'y':
    return y;
  case 'g':
    return g;
  case 'b':
    return b;
  case 'v':
    return v;
  default:
    return -1;
  }
}

int main(int argc, char **argv) {

  // FILE *f = fopen("test.txt", "r");
  FILE *f = fopen("input.txt", "r");
  if (f == NULL) {
    perror("fopen");
    return 1;
  }

  size_t res = 0;
  char c = '\0';
  Color current = r;

  while ((c = fgetc(f)) != EOF) {
    if (c == '\n' || c == ' ')
      continue;

    Color target = get_color(c);

    int d = (target - current + 6) % 6;
    if (d == 0)
      d = 6;

    res += d;
    current = target;
  }

  printf("%zu\n", res);
  
  res = 0;
  current = r;
  rewind(f);

  size_t freq[6] = {0};

  while ((c = fgetc(f)) != EOF) {
    if (c == '\n' || c == ' ')
      continue;

    Color target = get_color(c);
    if (target < r || target > v)
      continue;

    freq[target]++;
  }

  size_t n = 0;
  for (int i = 0; i < 6; i++)
    n += freq[i];

  for (size_t i = 0; i < n; i++) {
    int best_distance = 0;
    Color best_color = r;

    for (int j = 0; j < 6; j++) {
      if (freq[j] == 0)
        continue;

      int d = (j - current + 6) % 6;
      if (d == 0)
        d = 6;

      if (d > best_distance) {
        best_distance = d;
        best_color = j;
      }
    }

    freq[best_color]--;
    res += best_distance;
    current = best_color;
  }

  printf("%zu\n", res);

  fclose(f);
  return 0;
}