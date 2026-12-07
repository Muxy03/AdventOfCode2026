
#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../nob.h"

typedef struct {
  int *items;
  size_t count;
  size_t capacity;
} IntArray;

typedef struct {
  int exists;
  IntArray neighbors;
} Node;

typedef struct {
  Node *items;
  size_t count;
  size_t capacity;
} NodeArray;

void ensure_node(NodeArray *nodes, int id) {
  while (nodes->count <= (size_t)id)
    nob_da_append(nodes, (Node){0});

  nodes->items[id].exists = 1;
}

int contains(IntArray *arr, int value) {
  for (size_t i = 0; i < arr->count; i++) {
    if (arr->items[i] == value)
      return 1;
  }

  return 0;
}

void add_edge(NodeArray *nodes, int a, int b) {
  ensure_node(nodes, a);
  ensure_node(nodes, b);

  if (!contains(&nodes->items[a].neighbors, b))
    nob_da_append(&nodes->items[a].neighbors, b);

  if (!contains(&nodes->items[b].neighbors, a))
    nob_da_append(&nodes->items[b].neighbors, a);
}

IntArray bfs(NodeArray *nodes, int start) {
  IntArray queue = {0};
  IntArray dist = {0};

  nob_da_resize(&dist, nodes->count);

  for (size_t i = 0; i < dist.count; i++)
    dist.items[i] = -1;

  dist.items[start] = 0;
  nob_da_append(&queue, start);

  size_t front = 0;

  while (front < queue.count) {
    int current = queue.items[front++];
    Node *node = &nodes->items[current];

    for (size_t i = 0; i < node->neighbors.count; i++) {
      int neighbor = node->neighbors.items[i];

      if (dist.items[neighbor] != -1)
        continue;

      dist.items[neighbor] = dist.items[current] + 1;
      nob_da_append(&queue, neighbor);
    }
  }

  nob_da_free(queue);

  return dist;
}

int find_center(NodeArray *nodes) {
  int center = -1;
  int min_eccentricity = __INT_MAX__;

  for (size_t i = 0; i < nodes->count; i++) {
    if (!nodes->items[i].exists)
      continue;

    IntArray dist = bfs(nodes, (int)i);
    int eccentricity = 0;

    for (size_t j = 0; j < nodes->count; j++) {
      if (!nodes->items[j].exists)
        continue;

      if (dist.items[j] == -1) {
        fprintf(stderr, "Graph is disconnected\n");
        nob_da_free(dist);
        return -1;
      }

      if (dist.items[j] > eccentricity)
        eccentricity = dist.items[j];
    }

    if (eccentricity < min_eccentricity) {
      min_eccentricity = eccentricity;
      center = (int)i;
    }

    nob_da_free(dist);
  }

  return center;
}

int manhattan(int x1, int y1, int x2, int y2) {
  return abs(x1 - x2) + abs(y1 - y2);
}

size_t count_nodes(NodeArray *nodes);

int orient_grid(NodeArray *nodes, IntArray dist[4], int *xmin, int *ymin,
                int *top_left, int *top_right) {

  const int ax[] = {47, 29, 56};
  const int ay[] = {30, 59, 35};
  const int aid[] = {1, 2, 3};

  size_t total = count_nodes(nodes);

  int side = 1;

  while ((size_t)side * side < total)
    side++;

  if ((size_t)side * side != total)
    return 0;

  int min_ax = ax[0], max_ax = ax[0];
  int min_ay = ay[0], max_ay = ay[0];

  for (int i = 1; i < 3; i++) {
    if (ax[i] < min_ax)
      min_ax = ax[i];
    if (ax[i] > max_ax)
      max_ax = ax[i];
    if (ay[i] < min_ay)
      min_ay = ay[i];
    if (ay[i] > max_ay)
      max_ay = ay[i];
  }

  const int permutations[24][4] = {
      {0, 1, 2, 3}, {0, 1, 3, 2}, {0, 2, 1, 3}, {0, 2, 3, 1}, {0, 3, 1, 2},
      {0, 3, 2, 1}, {1, 0, 2, 3}, {1, 0, 3, 2}, {1, 2, 0, 3}, {1, 2, 3, 0},
      {1, 3, 0, 2}, {1, 3, 2, 0}, {2, 0, 1, 3}, {2, 0, 3, 1}, {2, 1, 0, 3},
      {2, 1, 3, 0}, {2, 3, 0, 1}, {2, 3, 1, 0}, {3, 0, 1, 2}, {3, 0, 2, 1},
      {3, 1, 0, 2}, {3, 1, 2, 0}, {3, 2, 0, 1}, {3, 2, 1, 0}};

  int found = 0;

  for (int x0 = max_ax - (side - 1); x0 <= min_ax; x0++) {
    for (int y0 = max_ay - (side - 1); y0 <= min_ay; y0++) {

      int gx[] = {x0, x0 + side - 1, x0, x0 + side - 1};

      int gy[] = {y0, y0, y0 + side - 1, y0 + side - 1};

      for (int p = 0; p < 24; p++) {
        int valid = 1;
        int tl = -1;
        int tr = -1;

        for (int c = 0; c < 4 && valid; c++) {
          int position = permutations[p][c];

          for (int a = 0; a < 3; a++) {
            int expected = manhattan(gx[position], gy[position], ax[a], ay[a]);

            if (dist[c].items[aid[a]] != expected) {
              valid = 0;
              break;
            }
          }

          if (position == 0)
            tl = c;
          if (position == 1)
            tr = c;
        }

        if (valid) {
          found++;

          *xmin = x0;
          *ymin = y0;
          *top_left = tl;
          *top_right = tr;
        }
      }
    }
  }

  return found == 1;
}

void calculate_target(IntArray dist[4], int tl, int tr, int xmin, int ymin,
                      int target, int side) {

  int dL = dist[tl].items[target];
  int dR = dist[tr].items[target];

  int x = (dL - dR + side - 1) / 2;
  int y = (dL + dR - side + 1) / 2;

  if (x < 0 || y < 0 || x >= side || y >= side) {
    fprintf(stderr, "Invalid target coordinates\n");
    return;
  }

  printf("Coordinates: %d,%d\n", xmin + x, ymin + y);
}

size_t count_nodes(NodeArray *nodes) {
  size_t count = 0;

  for (size_t i = 0; i < nodes->count; i++) {
    if (nodes->items[i].exists)
      count++;
  }

  return count;
}

int main(int argc, char **argv) {
  const char *path = argc > 1 ? argv[1] : "input.txt";

  FILE *f = fopen(path, "r");

  if (f == NULL) {
    perror("fopen");
    return 1;
  }

  NodeArray nodes = {0};

  char *line = NULL;
  size_t len = 0;

  while (getline(&line, &len, f) != -1) {
    char *dash = strchr(line, '-');

    if (dash == NULL)
      continue;

    *dash = '\0';

    int from = atoi(line);

    char *token = strtok(dash + 1, ",");

    while (token != NULL) {
      int to = atoi(token);
      add_edge(&nodes, from, to);
      token = strtok(NULL, ",");
    }
  }

  free(line);
  fclose(f);

  // Part One
  int center = find_center(&nodes);

  if (center != -1)
    printf("Part One: %d\n", center);

  // Validate target
  const size_t target = 2026;

  if (nodes.count <= target || !nodes.items[target].exists) {
    fprintf(stderr, "Light %zu not found\n", target);
    return 1;
  }

  // Find grid corners
  IntArray corners = {0};

  for (size_t i = 0; i < nodes.count; i++) {
    if (nodes.items[i].exists && nodes.items[i].neighbors.count == 2) {
      nob_da_append(&corners, (int)i);
    }
  }

  if (corners.count != 4) {
    fprintf(stderr, "Expected 4 corners, found %zu\n", corners.count);
    return 1;
  }

  // Grid dimensions
  size_t total = count_nodes(&nodes);

  int side = 1;

  while ((size_t)side * side < total)
    side++;

  if ((size_t)side * side != total) {
    fprintf(stderr, "Grid is not square: %zu nodes\n", total);
    return 1;
  }

  // BFS from each corner
  IntArray dist[4];

  for (int i = 0; i < 4; i++)
    dist[i] = bfs(&nodes, corners.items[i]);

  // Determine orientation
  int xmin, ymin;
  int tl, tr;

  if (!orient_grid(&nodes, dist, &xmin, &ymin, &tl, &tr)) {
    fprintf(stderr, "Could not uniquely orient grid\n");
    return 1;
  }

  // Part Two
  calculate_target(dist, tl, tr, xmin, ymin, target, side);

  // Cleanup
  for (int i = 0; i < 4; i++)
    nob_da_free(dist[i]);

  nob_da_free(corners);

  for (size_t i = 0; i < nodes.count; i++)
    nob_da_free(nodes.items[i].neighbors);

  nob_da_free(nodes);

  return 0;
}
