/*
 * Name: Daniel Grbac Bravo
 * Student ID: S5482585
 *
 * You must include this in your submission.
 */

/* Uncomment to enable the ANSI terminal visualiser (not used by the judge) */
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define MAX_SIZE 1024
#define CHUNK 16

typedef struct {
  int rows, cols;
  unsigned char cells[MAX_SIZE][MAX_SIZE];
} GridType;

typedef struct {
  int top, left, bottom, right;
} Box;

static inline int box_is_empty(Box b) { return (b.top < 0); }

typedef struct {
  Box *chunks;
  int count;
} ChunkList;

static long histogram[9];
static pthread_mutex_t histogram_mutex = PTHREAD_MUTEX_INITIALIZER;

ChunkList compute_chunks(Box box) {
  ChunkList out = {.chunks = NULL, .count = 0};

  if (box_is_empty(box)) {
    return out;
  }

  int height = box.bottom - box.top + 1;
  int width = box.right - box.left + 1;

  int nrows = (height + CHUNK - 1) / CHUNK;
  int ncols = (width + CHUNK - 1) / CHUNK;

  out.count = nrows * ncols;
  out.chunks = malloc((size_t)out.count * sizeof(Box));
  if (!out.chunks) {
    out.count = 0;
    return out;
  }

  int idx = 0;
  for (int i = 0; i < nrows; i++) {
    for (int j = 0; j < ncols; j++) {
      int top = box.top + i * CHUNK;
      int left = box.left + j * CHUNK;

      Box ch;
      ch.top = top;
      ch.left = left;
      ch.bottom = top + CHUNK - 1;
      ch.right = left + CHUNK - 1;

      if (ch.bottom > box.bottom) {
        ch.bottom = box.bottom;
      }
      if (ch.right > box.right) {
        ch.right = box.right;
      }

      out.chunks[idx++] = ch;
    }
  }
  return out;
}

static inline Box empty_box(void) {
  Box b;
  b.top = -1;
  b.left = 0;
  b.bottom = -1;
  b.right = -1;
  return b;
}

static Box compute_bounding_box(const GridType *g) {
  int minr = g->rows, minc = g->cols;
  int maxr = -1, maxc = -1;

  for (int r = 0; r < g->rows; r++) {
    for (int c = 0; c < g->cols; c++) {
      if (g->cells[r][c]) {
        if (r < minr) {
          minr = r;
        }
        if (c < minc) {
          minc = c;
        }
        if (r > maxr) {
          maxr = r;
        }
        if (c > maxc) {
          maxc = c;
        }
      }
    }
  }

  if (maxr < 0) {
    return empty_box();
  }

  Box b;
  b.top = minr;
  b.left = minc;
  b.bottom = maxr;
  b.right = maxc;
  return b;
}

static Box expand_box_clamped(Box b, int rows, int cols) {
  if (box_is_empty(b)) {
    return b;
  }

  if (b.top > 0) {
    b.top--;
  }
  if (b.left > 0) {
    b.left--;
  }
  if (b.bottom < rows - 1) {
    b.bottom++;
  }
  if (b.right < cols - 1) {
    b.right++;
  }
  return b;
}

static inline int count_neighbours(const GridType *g, int r, int c) {
  int cnt = 0;
  for (int dr = -1; dr <= 1; dr++) {
    for (int dc = -1; dc <= 1; dc++) {
      if (dr == 0 && dc == 0) {
        continue;
      }
      int rr = r + dr;
      int cc = c + dc;
      if (rr < 0 || rr >= g->rows || cc < 0 || cc >= g->cols) {
        continue;
      }
      cnt += (g->cells[rr][cc] ? 1 : 0);
    }
  }
  return cnt;
}

typedef struct {
  const GridType *current;
  GridType *next;
  Box chunk;
  long local_hist[9];
} thread_arg_t;

static void *worker(void *vp) {
  thread_arg_t *arg = (thread_arg_t *)vp;
  memset(arg->local_hist, 0, sizeof(arg->local_hist));

  for (int r = arg->chunk.top; r <= arg->chunk.bottom; r++) {
    for (int c = arg->chunk.left; c <= arg->chunk.right; c++) {
      int n = count_neighbours(arg->current, r, c);
      arg->local_hist[n]++;

      unsigned char alive = arg->current->cells[r][c];
      unsigned char next_alive = 0;

      if (!alive) {
        if (n == 3) {
          next_alive = 1;
        }
      } else {
        if (n == 2 || n == 3) {
          next_alive = 1;
        }
      }

      arg->next->cells[r][c] = next_alive;
    }
  }

  pthread_mutex_lock(&histogram_mutex);
  for (int i = 0; i < 9; i++) {
    histogram[i] += arg->local_hist[i];
  }
  pthread_mutex_unlock(&histogram_mutex);

  return NULL;
}

void simulate_generation(const GridType *current, GridType *next) {
  memset(histogram, 0, sizeof(histogram));

  Box bb = compute_bounding_box(current);

  if (box_is_empty(bb)) {
    histogram[0] = (long)current->rows * (long)current->cols;
    return;
  }

  Box expanded = expand_box_clamped(bb, current->rows, current->cols);

  ChunkList chunks = compute_chunks(expanded);
  if (chunks.count <= 0 || chunks.chunks == NULL) {
    histogram[0] = (long)current->rows * (long)current->cols;
    if (chunks.chunks) {
      free(chunks.chunks);
    }
    return;
  }

  pthread_t *tids = malloc((size_t)chunks.count * sizeof(pthread_t));
  thread_arg_t *args = malloc((size_t)chunks.count * sizeof(thread_arg_t));

  if (!tids || !args) {
    for (int i = 0; i < chunks.count; i++) {
      thread_arg_t a;
      a.current = current;
      a.next = next;
      a.chunk = chunks.chunks[i];
      worker(&a);
    }
    free(tids);
    free(args);
    free(chunks.chunks);
  } else {
    for (int i = 0; i < chunks.count; i++) {
      args[i].current = current;
      args[i].next = next;
      args[i].chunk = chunks.chunks[i];
      pthread_create(&tids[i], NULL, worker, &args[i]);
    }

    for (int i = 0; i < chunks.count; i++) {
      pthread_join(tids[i], NULL);
    }

    free(tids);
    free(args);
    free(chunks.chunks);
  }

  long box_cells = (long)(expanded.bottom - expanded.top + 1) *
                   (long)(expanded.right - expanded.left + 1);
  long total_cells = (long)current->rows * (long)current->cols;
  long outside = total_cells - box_cells;
  if (outside > 0) {
    histogram[0] += outside;
  }
}

static void print_grid(const GridType *g) {
  for (int r = 0; r < g->rows; r++) {
    for (int c = 0; c < g->cols; c++) {
      putchar(g->cells[r][c] ? '#' : '.');
    }
    putchar('\n');
  }
}

static void print_histogram(int gen) {
  printf("Generation %d:", gen);
  for (int i = 0; i < 9; i++) {
    printf(" %ld", histogram[i]);
  }
  printf("\n");
}

#ifdef VISUALIZE
static void display(const GridType *g, int gen) {
  printf("\033[2J\033[H");
  printf("Generation %d\n", gen);
  int dr = g->rows < 60 ? g->rows : 60;
  int dc = g->cols < 120 ? g->cols : 120;
  for (int r = 0; r < dr; r++) {
    for (int c = 0; c < dc; c++) {
      putchar(g->cells[r][c] ? '#' : '.');
    }
    putchar('\n');
  }
  print_histogram(gen);
  fflush(stdout);
  usleep(200000);
}
#endif

static void read_input(GridType *g, int *generations) {
  int n_alive;
  scanf("%d %d", &g->rows, &g->cols);
  scanf("%d", &n_alive);
  memset(g->cells, 0, sizeof(g->cells));
  for (int i = 0; i < n_alive; i++) {
    int r, c;
    scanf("%d %d", &r, &c);
    g->cells[r][c] = 1;
  }
  scanf("%d", generations);
}

int main(void) {
  static GridType grid_a, grid_b;
  int generations;

  read_input(&grid_a, &generations);
  grid_b.rows = grid_a.rows;
  grid_b.cols = grid_a.cols;

  GridType *current = &grid_a;
  GridType *next = &grid_b;

  for (int gen = 1; gen <= generations; gen++) {
    memset(next->cells, 0, sizeof(next->cells));

    simulate_generation(current, next);

    GridType *tmp = current;
    current = next;
    next = tmp;

    print_histogram(gen);
#ifdef VISUALIZE
    display(current, gen);
#endif
  }

  print_grid(current);
  return 0;
}
