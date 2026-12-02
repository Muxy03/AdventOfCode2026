#include <stdio.h>
#include <stdlib.h>

#define SIZE 1000

int main(int argc, char **argv) {
  const char *path = argc > 1 ? argv[1] : "input.txt";
  FILE *f = fopen(path, "r");
  if (f == NULL) {
    perror("fopen");
    return 1;
  }

  int n = 0;
  size_t freq[SIZE] = {0};
  while (fscanf(f, "%d", &n) == 1) {
    if (n < 0 || n >= SIZE) {
      fprintf(stderr, "value out of range: %d\n", n);
      fclose(f);
      return 1;
    }
    freq[n]++;
  }

  fclose(f);

  int top[3] = {-1, -1, -1};
  for (int i = 0; i < SIZE; ++i) {
    if (freq[i] == 0)
      continue;
    if (top[0] < 0 || freq[i] > freq[top[0]]) {
      top[2] = top[1];
      top[1] = top[0];
      top[0] = i;
    } else if (top[1] < 0 || freq[i] > freq[top[1]]) {
      top[2] = top[1];
      top[1] = i;
    } else if (top[2] < 0 || freq[i] > freq[top[2]]) {
      top[2] = i;
    }
  }

  printf("top: %d\n", top[0] * top[1] * top[2]);

  int bottom[3] = {-1, -1, -1};
  for (int i = 0; i < SIZE; ++i) {
    if (freq[i] == 0)
      continue;
    if (bottom[0] < 0 || freq[i] < freq[bottom[0]]) {
      bottom[2] = bottom[1];
      bottom[1] = bottom[0];
      bottom[0] = i;
    } else if (bottom[1] < 0 || freq[i] < freq[bottom[1]]) {
      bottom[2] = bottom[1];
      bottom[1] = i;
    } else if (bottom[2] < 0 || freq[i] < freq[bottom[2]]) {
      bottom[2] = i;
    }
  }

  printf("bottom %d\n", bottom[0] * bottom[1] * bottom[2]);

  return 0;
}
