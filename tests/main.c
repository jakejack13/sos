/** Tests for the parts of sos that do not depend on hardware. Built in place of src/exe/main.c by `make test` */

#include "alloc/pagealloc.h"
#include "lib/list.h"
#include "lib/queue.h"
#include "proc/scheduler.h"
#include "stdlib/stdalloc.h"
#include "stdlib/stdio.h"
#include "stdlib/stdstr.h"

#define STR_(x) #x
#define STR(x) STR_(x)
/** Prints the location of the check if it does not hold */
#define CHECK(cond) check(cond, "FAILED line " STR(__LINE__) ": " #cond "\n")

#define NUM_CHUNKS 300
#define MAX_SIZE 700

static int failures = 0;

static void check(bool ok, const char *message) {
    if (ok) return;
    failures++;
    prints(message);
}

/** Returns true if the first n bytes of p are all c */
static bool filled(const unsigned char *p, unsigned char c, size_t n) {
    for (size_t i = 0; i < n; i++) {
        if (p[i] != c) return false;
    }
    return true;
}

static void test_pages() {
    char *a = page_alloc();
    char *b = page_alloc();
    CHECK(a != NULL && b != NULL && a != b);
    memset(a, 1, PAGE_SIZE);
    CHECK(!page_free(a + 1));
    CHECK(!page_free(&failures));
    CHECK(page_free(a));
    char *c = page_alloc();
    CHECK(c == a);
    CHECK(filled((unsigned char *) c, 0, PAGE_SIZE));
    CHECK(page_free(b));
    CHECK(page_free(c));
}

static void test_heap() {
    char *a = malloc(1);
    char *b = malloc(100);
    CHECK(a != NULL && b != NULL);
    CHECK(!free(b + 16)); // inside a chunk
    CHECK(!free(b + 1));
    CHECK(!free(&failures));
    CHECK(free(b));
    CHECK(!free(b)); // already freed
    CHECK(malloc(100) == b);
    CHECK(malloc(0) == NULL);
    CHECK(malloc(PAGE_SIZE) == NULL);
    CHECK(malloc((size_t) -1) == NULL);
    CHECK(realloc(b, PAGE_SIZE) == NULL);
    CHECK(realloc(b, 10) == b);
    CHECK(free(b));
    CHECK(free(a));
}

/** Allocates, resizes and frees chunks in a random order while checking that none overlap */
static void test_heap_random() {
    static unsigned char *chunks[NUM_CHUNKS];
    static size_t sizes[NUM_CHUNKS];
    unsigned int random = 1;
    for (int step = 0; step < 20000; step++) {
        random = random * 1103515245u + 12345u;
        int i = (random >> 16) % NUM_CHUNKS;
        size_t size = 1 + (random >> 8) % MAX_SIZE;
        if (chunks[i] == NULL) {
            chunks[i] = malloc(size);
        } else {
            CHECK(filled(chunks[i], i, sizes[i]));
            if (step % 3 != 0) {
                CHECK(free(chunks[i]));
                chunks[i] = NULL;
                continue;
            }
            chunks[i] = realloc(chunks[i], size);
            CHECK(filled(chunks[i], i, size < sizes[i] ? size : sizes[i]));
        }
        CHECK(chunks[i] != NULL && (unsigned long) chunks[i] % 16 == 0);
        sizes[i] = size;
        memset(chunks[i], i, size);
    }
    for (int i = 0; i < NUM_CHUNKS; i++) {
        if (chunks[i] != NULL) CHECK(free(chunks[i]));
    }
}

static void test_queue() {
    int a, b;
    struct queue q;
    queue_init(&q);
    CHECK(queue_peek(&q) == NULL && queue_dequeue(&q) == NULL);
    queue_enqueue(&q, &a);
    queue_enqueue(&q, &b);
    CHECK(queue_size(&q) == 2);
    CHECK(queue_peek(&q) == &a);
    CHECK(queue_dequeue(&q) == &a);
    queue_free(&q);
    CHECK(queue_empty(&q));
}

static void test_list() {
    int a, b;
    struct list l;
    list_init(&l);
    list_add(&l, &a);
    list_add(&l, &b);
    list_remove(&l, &a);
    CHECK(list_size(&l) == 1);
    CHECK(list_contains(&l, &b) && !list_contains(&l, &a));
    list_free(&l);
}

static int child_main(int argc, char **argv) {
    CHECK(malloc(100) != NULL); // left for the scheduler to clean up
    return argc;
}

static struct program child = { .name = "child", .main = child_main };

static int parent_main(int argc, char **argv) {
    pid_t first = scheduler_spawn(&child, argc + 1, NULL);
    pid_t second = scheduler_spawn(&child, argc + 2, NULL);
    CHECK(scheduler_wait(second) == argc + 2);
    CHECK(scheduler_wait(first) == argc + 1);
    return argc;
}

static struct program parent = { .name = "parent", .main = parent_main };

/** Runs more processes than there are process slots, or pages if they leaked */
static void test_processes() {
    for (int i = 0; i < 5000; i++) {
        pid_t pid = scheduler_spawn(&parent, i, NULL);
        CHECK(pid != 0);
        CHECK(scheduler_wait(pid) == i);
        CHECK(scheduler_wait(pid) == -1); // already waited for
    }
}

int main() {
    stdalloc_init();
    stdio_init();
    scheduler_init();

    test_pages();
    test_heap();
    test_heap_random();
    test_queue();
    test_list();
    test_processes();

    prints(failures == 0 ? "All tests passed\n" : "Some tests failed\n");
    return failures != 0;
}
