#include <stdio.h>
#include <stdlib.h>

typedef enum { r = 0, o = 1, y = 2, g = 3, b = 4, v = 5 } Color;

static int get_color(int c) {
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

static int step_cost(int from, int to) {
  int d = (to - from + 6) % 6;
  return d == 0 ? 6 : d;
}

int main(int argc, char **argv) {
  const char *path = argc > 1 ? argv[1] : "input.txt";
  FILE *f = fopen(path, "r");
  if (f == NULL) {
    perror("fopen");
    return 1;
  }

  int res = 0;
  int c;
  int current = r;

  while ((c = fgetc(f)) != EOF) {
    if (c == '\n' || c == ' ')
      continue;

    int target = get_color(c);
    if (target < 0)
      continue;

    res += step_cost(current, target);
    current = target;
  }

  printf("%d\n", res);

  res = 0;
  current = r;
  rewind(f);

  size_t freq[6] = {0};

  while ((c = fgetc(f)) != EOF) {
    if (c == '\n' || c == ' ')
      continue;

    int target = get_color(c);
    if (target < 0)
      continue;

    freq[target]++;
  }

  size_t n = 0;
  for (int i = 0; i < 6; i++)
    n += freq[i];

  // Greedily place remaining colors to maximize total step cost.
  for (size_t i = 0; i < n; i++) {
    int best_distance = 0;
    int best_color = r;

    for (int j = 0; j < 6; j++) {
      if (freq[j] == 0)
        continue;

      int d = step_cost(current, j);
      if (d > best_distance) {
        best_distance = d;
        best_color = j;
      }
    }

    freq[best_color]--;
    res += best_distance;
    current = best_color;
  }

  printf("%d\n", res);

  fclose(f);
  return 0;
}
