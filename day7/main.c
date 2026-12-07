
#define _POSIX_C_SOURCE 200809L

#include <ctype.h>
#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define NAME_SIZE 64
#define EPSILON 1e-12L

typedef struct {
  char name[NAME_SIZE];
} Location;

typedef struct {
  enum { ABSOLUTE, RELATIVE, BETWEEN } type;

  int target;
  int a;
  int b;

  long long dx;
  long long dy;
} Instruction;

typedef struct {
  Location *items;
  size_t count;
  size_t capacity;
} Locations;

typedef struct {
  Instruction *items;
  size_t count;
  size_t capacity;
} Instructions;

/* -------------------------------------------------- */
/* Dynamic arrays                                     */
/* -------------------------------------------------- */

static void *grow_array(void *array, size_t *capacity, size_t element_size,
                        size_t required) {
  if (*capacity >= required)
    return array;

  size_t new_capacity = *capacity ? *capacity * 2 : 16;

  while (new_capacity < required)
    new_capacity *= 2;

  void *result = realloc(array, new_capacity * element_size);

  if (result == NULL) {
    perror("realloc");
    exit(EXIT_FAILURE);
  }

  *capacity = new_capacity;
  return result;
}

/* -------------------------------------------------- */
/* Locations                                          */
/* -------------------------------------------------- */

static int get_location(Locations *locations, const char *name) {
  for (size_t i = 0; i < locations->count; i++) {
    if (strcmp(locations->items[i].name, name) == 0)
      return (int)i;
  }

  locations->items = grow_array(locations->items, &locations->capacity,
                                sizeof(Location), locations->count + 1);

  int index = (int)locations->count++;

  snprintf(locations->items[index].name, NAME_SIZE, "%s", name);

  return index;
}

static void append_instruction(Instructions *instructions,
                               Instruction instruction) {
  instructions->items =
      grow_array(instructions->items, &instructions->capacity,
                 sizeof(Instruction), instructions->count + 1);

  instructions->items[instructions->count++] = instruction;
}

/* -------------------------------------------------- */
/* Parsing                                            */
/* -------------------------------------------------- */

static bool only_whitespace(const char *s) {
  while (*s) {
    if (!isspace((unsigned char)*s))
      return false;

    s++;
  }

  return true;
}

static bool parse_line(char *line, Locations *locations,
                       Instructions *instructions) {
  char target_name[NAME_SIZE];
  char a_name[NAME_SIZE];
  char b_name[NAME_SIZE];

  long long x, y;
  int consumed = 0;

  /* Absolute: X is at 123,456 */

  if (sscanf(line, " %63s is at %lld,%lld %n", target_name, &x, &y,
             &consumed) == 3 &&
      only_whitespace(line + consumed)) {

    Instruction instruction = {.type = ABSOLUTE,
                               .target = get_location(locations, target_name),
                               .dx = x,
                               .dy = y};

    append_instruction(instructions, instruction);
    return true;
  }

  /* Relative: X is +10,-20 from Y */

  consumed = 0;

  if (sscanf(line, " %63s is %lld,%lld from %63s %n", target_name, &x, &y,
             a_name, &consumed) == 4 &&
      only_whitespace(line + consumed)) {

    Instruction instruction = {.type = RELATIVE,
                               .target = get_location(locations, target_name),
                               .a = get_location(locations, a_name),
                               .dx = x,
                               .dy = y};

    append_instruction(instructions, instruction);
    return true;
  }

  /* Between: X is between Y and Z */

  consumed = 0;

  if (sscanf(line, " %63s is between %63s and %63s %n", target_name, a_name,
             b_name, &consumed) == 3 &&
      only_whitespace(line + consumed)) {

    Instruction instruction = {.type = BETWEEN,
                               .target = get_location(locations, target_name),
                               .a = get_location(locations, a_name),
                               .b = get_location(locations, b_name)};

    append_instruction(instructions, instruction);
    return true;
  }

  if (only_whitespace(line))
    return true;

  return false;
}

static bool parse_input(FILE *file, Locations *locations,
                        Instructions *instructions) {
  char *line = NULL;
  size_t capacity = 0;
  ssize_t length;
  size_t line_number = 0;

  while ((length = getline(&line, &capacity, file)) != -1) {
    (void)length;
    line_number++;

    if (!parse_line(line, locations, instructions)) {
      fprintf(stderr, "Could not parse line %zu: %s", line_number, line);

      free(line);
      return false;
    }
  }

  free(line);
  return true;
}

/* -------------------------------------------------- */
/* Linear system                                      */
/* -------------------------------------------------- */

/*
 * Each instruction becomes an equation:
 *
 * ABSOLUTE:
 *     target = dx
 *
 * RELATIVE:
 *     target - a = dx
 *
 * BETWEEN:
 *     2 * target - a - b = 0
 *
 * We solve both coordinate dimensions simultaneously.
 *
 * The augmented matrix has:
 *
 *     [ coefficients | x | y ]
 */

static void add_coefficient(long double *matrix, size_t columns, size_t row,
                            int variable, long double value) {
  matrix[row * columns + (size_t)variable] += value;
}

typedef struct {
  bool consistent_x;
  bool consistent_y;

  bool *unique;
  long double *x;
  long double *y;
} Solution;

static Solution solve_system(const Locations *locations,
                             const Instructions *instructions) {
  size_t n = locations->count;
  size_t m = instructions->count;
  size_t columns = n + 2;

  Solution solution = {0};

  solution.unique = calloc(n, sizeof(bool));
  solution.x = calloc(n, sizeof(long double));
  solution.y = calloc(n, sizeof(long double));

  if (solution.unique == NULL || solution.x == NULL || solution.y == NULL) {
    perror("calloc");
    exit(EXIT_FAILURE);
  }

  if (m == 0 || n == 0) {
    solution.consistent_x = true;
    solution.consistent_y = true;
    return solution;
  }

  long double *matrix = calloc(m * columns, sizeof(long double));

  if (matrix == NULL) {
    perror("calloc");
    exit(EXIT_FAILURE);
  }

  /* Build the equations. */

  for (size_t row = 0; row < m; row++) {
    const Instruction *ins = &instructions->items[row];

    switch (ins->type) {
    case ABSOLUTE:
      add_coefficient(matrix, columns, row, ins->target, 1);
      matrix[row * columns + n] = (long double)ins->dx;
      matrix[row * columns + n + 1] = (long double)ins->dy;
      break;

    case RELATIVE:
      add_coefficient(matrix, columns, row, ins->target, 1);
      add_coefficient(matrix, columns, row, ins->a, -1);

      matrix[row * columns + n] = (long double)ins->dx;
      matrix[row * columns + n + 1] = (long double)ins->dy;
      break;

    case BETWEEN:
      add_coefficient(matrix, columns, row, ins->target, 2);
      add_coefficient(matrix, columns, row, ins->a, -1);
      add_coefficient(matrix, columns, row, ins->b, -1);
      break;
    }
  }

  int *pivot_row = malloc(n * sizeof(int));

  if (pivot_row == NULL) {
    perror("malloc");
    exit(EXIT_FAILURE);
  }

  for (size_t col = 0; col < n; col++)
    pivot_row[col] = -1;

  /*
   * Gauss-Jordan elimination with partial pivoting.
   */

  size_t rank = 0;

  for (size_t col = 0; col < n && rank < m; col++) {
    size_t best = rank;

    for (size_t row = rank + 1; row < m; row++) {
      if (fabsl(matrix[row * columns + col]) >
          fabsl(matrix[best * columns + col])) {
        best = row;
      }
    }

    if (fabsl(matrix[best * columns + col]) < EPSILON)
      continue;

    /* Swap pivot row into position. */

    if (best != rank) {
      for (size_t j = 0; j < columns; j++) {
        long double tmp = matrix[rank * columns + j];

        matrix[rank * columns + j] = matrix[best * columns + j];

        matrix[best * columns + j] = tmp;
      }
    }

    /* Normalize pivot row. */

    long double pivot = matrix[rank * columns + col];

    for (size_t j = 0; j < columns; j++)
      matrix[rank * columns + j] /= pivot;

    /* Eliminate this column from every other row. */

    for (size_t row = 0; row < m; row++) {
      if (row == rank)
        continue;

      long double factor = matrix[row * columns + col];

      if (fabsl(factor) < EPSILON)
        continue;

      for (size_t j = 0; j < columns; j++) {
        matrix[row * columns + j] -= factor * matrix[rank * columns + j];
      }
    }

    pivot_row[col] = (int)rank;
    rank++;
  }

  /*
   * Check consistency.
   */

  solution.consistent_x = true;
  solution.consistent_y = true;

  for (size_t row = 0; row < m; row++) {
    bool zero_row = true;

    for (size_t col = 0; col < n; col++) {
      if (fabsl(matrix[row * columns + col]) >= EPSILON) {
        zero_row = false;
        break;
      }
    }

    if (zero_row) {
      if (fabsl(matrix[row * columns + n]) >= EPSILON)
        solution.consistent_x = false;

      if (fabsl(matrix[row * columns + n + 1]) >= EPSILON)
        solution.consistent_y = false;
    }
  }

  /*
   * A pivot variable is uniquely determined only if its
   * row does not depend on any free variable.
   */

  for (size_t col = 0; col < n; col++) {
    int row = pivot_row[col];

    if (row < 0)
      continue;

    bool is_unique = true;

    for (size_t free_col = 0; free_col < n; free_col++) {
      if (pivot_row[free_col] != -1)
        continue;

      if (fabsl(matrix[(size_t)row * columns + free_col]) >= EPSILON) {
        is_unique = false;
        break;
      }
    }

    solution.unique[col] = is_unique;

    if (is_unique) {
      solution.x[col] = matrix[(size_t)row * columns + n];
      solution.y[col] = matrix[(size_t)row * columns + n + 1];
    }
  }

  free(pivot_row);
  free(matrix);

  return solution;
}

/* -------------------------------------------------- */
/* Output                                             */
/* -------------------------------------------------- */

static void print_coordinate(const char *name, int index,
                             const Locations *locations,
                             const Solution *solution) {
  if (index < 0) {
    printf("%s: NOT FOUND\n", name);
    return;
  }

  if (!solution->consistent_x || !solution->consistent_y) {
    printf("%s: INCONSISTENT SYSTEM\n", name);
    return;
  }

  if (!solution->unique[index]) {
    printf("%s: UNKNOWN (not uniquely determined)\n", name);
    return;
  }

  printf("%s: %.0Lf,%.0Lf\n", locations->items[index].name, solution->x[index],
         solution->y[index]);
}

/* -------------------------------------------------- */
/* Main                                               */
/* -------------------------------------------------- */

int main(int argc, char **argv) {
  const char *path = argc > 1 ? argv[1] : "input.txt";

  FILE *file = fopen(path, "r");

  if (file == NULL) {
    perror("fopen");
    return EXIT_FAILURE;
  }

  Locations locations = {0};
  Instructions instructions = {0};

  if (!parse_input(file, &locations, &instructions)) {
    fclose(file);
    free(locations.items);
    free(instructions.items);
    return EXIT_FAILURE;
  }

  fclose(file);

  /*
   * Ensure both requested locations exist.
   */

  int shovel = get_location(&locations, "SHOVEL");
  int x_location = get_location(&locations, "X");

  printf("Locations: %zu\n", locations.count);
  printf("Instructions: %zu\n\n", instructions.count);

  Solution solution = solve_system(&locations, &instructions);

  if (!solution.consistent_x || !solution.consistent_y) {
    fprintf(stderr, "The input equations are inconsistent.\n");
  }

  print_coordinate("SHOVEL", shovel, &locations, &solution);
  print_coordinate("X", x_location, &locations, &solution);

  free(solution.unique);
  free(solution.x);
  free(solution.y);

  free(locations.items);
  free(instructions.items);

  return (solution.consistent_x && solution.consistent_y) ? EXIT_SUCCESS
                                                          : EXIT_FAILURE;
}
