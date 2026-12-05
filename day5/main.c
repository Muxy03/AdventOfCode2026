
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <inttypes.h>

#include "../nob.h"

#define MAX_STATES 10000
#define MAX_PRESSES 3

typedef int64_t ll;

typedef enum {
    APPEND,
    MULTIPLY,
    DIVIDE,
    REPLACE,
    OCT,
    BKSP
} ButtonType;

typedef struct {
    ButtonType type;
    int a;
    int b;
} Button;

typedef struct {
    Button *items;
    size_t count;
    size_t capacity;
} Buttons;

typedef struct {
    ll *items;
    size_t count;
    size_t capacity;
} Numbers;

void parse_button(const char *token, Buttons *buttons) {
    Button btn = {0};

    if (strcmp(token, "[oct]") == 0) {
        btn.type = OCT;
    }
    else if (strcmp(token, "[bksp]") == 0) {
        btn.type = BKSP;
    }
    else {
        int a, b;

        if (sscanf(token, "[*%d]", &a) == 1) {
            btn.type = MULTIPLY;
            btn.a    = a;
        }
        else if (sscanf(token, "[/%d]", &a) == 1) {
            btn.type = DIVIDE;
            btn.a    = a;
        }
        else if (sscanf(token, "[%d->%d]", &a, &b) == 2) {
            btn.type = REPLACE;
            btn.a    = a;
            btn.b    = b;
        }
        else if (sscanf(token, "[%d]", &a) == 1) {
            btn.type = APPEND;
            btn.a    = a;
        }
        else {
            fprintf(stderr, "Invalid button: %s\n", token);
            exit(EXIT_FAILURE);
        }
    }

    nob_da_append(buttons, btn);
}

ll replace_digit(ll n, int from, int to) {
    if (n == 0)
        return from == 0 ? to : 0;

    ll result = 0;
    ll place  = 1;

    while (n > 0) {
        int digit = n % 10;

        if (digit == from)
            digit = to;

        result += digit * place;
        place  *= 10;
        n      /= 10;
    }

    return result;
}

ll to_octal_digits(ll n) {
    ll result = 0;
    ll place  = 1;

    while (n > 0) {
        result += (n % 8) * place;
        n      /= 8;
        place  *= 10;
    }

    return result;
}

ll apply_button(ll n, Button btn) {
    switch (btn.type) {
    case   APPEND        : 
    return n == 0 ? btn.a: n * 10 + btn.a;

    case MULTIPLY: 
        return n * btn.a;

    case DIVIDE: 
        return n / btn.a;

    case REPLACE: 
        return replace_digit(n, btn.a, btn.b);

    case OCT: 
        return to_octal_digits(n);

    case BKSP: 
        return n / 10;
    }

    return n;
}

  // ---------------- PART ONE ----------------

int contains(const Numbers *numbers, ll value) {
    for (size_t i = 0; i < numbers->count; i++) {
        if (numbers->items[i] == value)
            return 1;
    }

    return 0;
}

void add_unique(Numbers *numbers, ll value) {
    if (!contains(numbers, value))
        nob_da_append(numbers, value);
}

ll part_one(const Buttons *buttons) {
    Numbers visited = {0};
    Numbers current = {0};
    Numbers next    = {0};

    nob_da_append(&visited, 0);
    nob_da_append(&current, 0);

    for (int depth = 0; depth < MAX_PRESSES; depth++) {
        next.count = 0;

        for (size_t i = 0; i < current.count; i++) {
            for (size_t j = 0; j < buttons->count; j++) {
                ll result = apply_button(
                    current.items[i],
                    buttons->items[j]
                );

                if (!contains(&visited, result)) {
                    nob_da_append(&visited, result);
                    nob_da_append(&next, result);
                }
            }
        }

        Numbers tmp     = current;
                current = next;
                next    = tmp;
    }

    ll sum = 0;

    for (size_t i = 0; i < visited.count; i++)
        sum += visited.items[i];

    nob_da_free(visited);
    nob_da_free(current);
    nob_da_free(next);

    return sum;
}

ll part_two(const Buttons *buttons) {
    uint8_t visited[MAX_STATES] = {0};
    int queue[MAX_STATES];

    int front = 0;
    int rear  = 0;

    visited[0]    = 1;
    queue[rear++] = 0;

    ll sum = 0;

    while (front < rear) {
        int current = queue[front++];

        sum += current;

        for (size_t i = 0; i < buttons->count; i++) {
            ll result = apply_button(current, buttons->items[i]);

              // More than four digits: button does nothing.
            if (result > 9999)
                result = current;

            int next = (int)result;

            if (!visited[next]) {
                visited[next] = 1;
                queue[rear++] = next;
            }
        }
    }

    return sum;
}

int main(int argc, char **argv) {
    const char *path = argc > 1 ? argv[1] : "input.txt";

    FILE *f = fopen(path, "r");

    if (f == NULL) {
        perror("fopen");
        return 1;
    }

    Buttons buttons = {0};
    char token[64];

    while (fscanf(f, "%63s", token) == 1)
        parse_button(token, &buttons);

    fclose(f);

    printf("Part One: %" PRId64 "\n", part_one(&buttons));
    printf("Part Two: %" PRId64 "\n", part_two(&buttons));

    nob_da_free(buttons);

    return 0;
}
