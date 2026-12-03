#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_ROWS 1000
#define MAX_COLS 1000
#define MAX_TREES (MAX_ROWS * MAX_COLS)

typedef struct {
  int r;
  int c;
} Point;

static char grid[MAX_ROWS][MAX_COLS + 2];
static Point trees[MAX_TREES];

int main(int argc, char **argv) {
  const char *path = argc > 1 ? argv[1] : "input.txt";
  FILE *f = fopen(path, "r");
  if (f == NULL) {
    perror("fopen");
    return 1;
  }

  int rows = 0;
  int cols = 0;
  int tree_count = 0;

  // Read the grid
  while (rows < MAX_ROWS && fgets(grid[rows], (int)sizeof(grid[rows]), f) != NULL) {
    size_t len = strcspn(grid[rows], "\r\n");
    bool had_nl = grid[rows][len] != '\0';
    grid[rows][len] = '\0';

    if (!had_nl && !feof(f)) {
      fprintf(stderr, "line too long\n");
      fclose(f);
      return 1;
    }
    if (len == 0)
      continue;

    if ((int)len > MAX_COLS) {
      fprintf(stderr, "line too long\n");
      fclose(f);
      return 1;
    }

    if (rows == 0) {
      cols = (int)len;
    } else if ((int)len != cols) {
      fprintf(stderr, "Invalid grid dimensions\n");
      fclose(f);
      return 1;
    }

    for (int c = 0; c < cols; c++) {
      if (grid[rows][c] == '#') {
        if (tree_count >= MAX_TREES) {
          fprintf(stderr, "too many trees\n");
          fclose(f);
          return 1;
        }
        trees[tree_count++] = (Point){rows, c};
      }
    }

    rows++;
  }

  if (rows == MAX_ROWS) {
    int extra = fgetc(f);
    if (extra != EOF) {
      fprintf(stderr, "too many rows\n");
      fclose(f);
      return 1;
    }
  }

  fclose(f);

  long long squares = 0;

  // Select two rows
  for (int top = 0; top < rows; top++) {
    for (int bottom = top + 1; bottom < rows; bottom++) {

      int d = bottom - top;

      // Select the left column
      for (int left = 0; left + d < cols; left++) {

        int right = left + d;

        // Check the four corners
        if (grid[top][left] == '#' && grid[top][right] == '#' &&
            grid[bottom][left] == '#' && grid[bottom][right] == '#') {

          squares++;
        }
      }
    }
  }

  printf("%lld\n", squares);

  squares = 0;

  for (int i = 0; i < tree_count; i++) {
    for (int j = i + 1; j < tree_count; j++) {

      int r1 = trees[i].r;
      int c1 = trees[i].c;

      int r2 = trees[j].r;
      int c2 = trees[j].c;

      int dx = c2 - c1;
      int dy = r2 - r1;

      // Orient the diagonal so dx is positive
      if (dx < 0) {
        dx = -dx;
        dy = -dy;
      }

      if (dx == 0)
        continue;

      int abs_dy = abs(dy);

      // Pick one canonical diagonal per square to avoid 4x counting.
      if (dx < abs_dy || (dx == abs_dy && dy < 0))
        continue;

      // The other corners must have integer coordinates
      if ((dx - dy) % 2 != 0)
        continue;

      // Calculate the remaining two corners
      int r3 = (r1 + r2 + dx) / 2;
      int c3 = (c1 + c2 - dy) / 2;

      int r4 = (r1 + r2 - dx) / 2;
      int c4 = (c1 + c2 + dy) / 2;

      // Check boundaries and tree positions
      if (r3 >= 0 && r3 < rows && c3 >= 0 && c3 < cols && r4 >= 0 &&
          r4 < rows && c4 >= 0 && c4 < cols && grid[r3][c3] == '#' &&
          grid[r4][c4] == '#') {

        squares++;
      }
    }
  }

  printf("%lld\n", squares);

  return 0;
}
