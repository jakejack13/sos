/** Tests for the parts of sos that do not depend on hardware. Built in place of src/exe/main.c by `make test` */

#include "alloc/pagealloc.h"
#include "lib/list.h"
#include "lib/map.h"
#include "lib/queue.h"
#include "proc/scheduler.h"
#include "proc/shell.h"
#include "stdlib/stdalloc.h"
#include "stdlib/stdhash.h"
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

static void test_calloc() {
    unsigned char *p = malloc(100);
    memset(p, 1, 100);
    CHECK(free(p));
    p = calloc(10, 10);
    CHECK(p != NULL && filled(p, 0, 100));
    CHECK(free(p));
    CHECK(calloc((size_t) -1 / 2, 4) == NULL);
}

static void test_map() {
    // Published FNV-1a test vectors
    CHECK(fnv_1a("", 0) == 0x811C9DC5);
    CHECK(fnv_1a("a", 1) == 0xE40C292C);
    CHECK(fnv_1a("foobar", 6) == 0xBF9CF968);

    static int keys[2000];
    int absent = -1;
    struct map m;
    map_init(&m);
    CHECK(map_get(&m, &absent, sizeof(int)) == NULL);
    for (int i = 0; i < 2000; i++) {
        keys[i] = i;
        map_put(&m, &keys[i], &keys[i], sizeof(int));
    }
    CHECK(m.used == 2000);
    for (int i = 0; i < 2000; i++) {
        int key = i; // equal to the stored key, but at another address
        CHECK(map_get(&m, &key, sizeof(int)) == &keys[i]);
    }
    CHECK(!map_contains(&m, &absent, sizeof(int)));

    map_put(&m, &keys[7], &absent, sizeof(int));
    CHECK(map_get(&m, &keys[7], sizeof(int)) == &absent);
    CHECK(m.used == 2000);

    // One key is a prefix of the other, and a NULL value still counts as present
    map_put(&m, "ab", &absent, 2);
    map_put(&m, "abc", NULL, 3);
    CHECK(map_get(&m, "ab", 2) == &absent);
    CHECK(map_contains(&m, "abc", 3) && map_get(&m, "abc", 3) == NULL);
    map_free(&m);
    CHECK(!map_contains(&m, &keys[0], sizeof(int)));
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

/** The order in which the processes of test_switching took their turns */
static char turns[7];
static int num_turns;

static int turns_main(int argc, char **argv) {
    for (int i = 0; i < 3; i++) {
        turns[num_turns++] = argv[0][0];
        scheduler_switch_if_due(); // not due yet
        scheduler_tick();
        scheduler_switch_if_due();
    }
    return 0;
}

static struct program turns_program = { .name = "turns", .main = turns_main };

static void test_switching() {
    // Processes get their own copy of the arguments, so these can change while they run
    char name[] = "a";
    char *argv[] = { name };
    pid_t a = scheduler_spawn(&turns_program, 1, argv);
    name[0] = 'b';
    pid_t b = scheduler_spawn(&turns_program, 1, argv);
    name[0] = 'c';
    CHECK(scheduler_wait(a) == 0);
    CHECK(scheduler_wait(b) == 0);
    CHECK(num_turns == 6 && memcmp(turns, "ababab", 6) == 0);
}

/** Set if a process kept running after it was interrupted */
static bool survived;

/** Takes a turn, like the timer would make it do */
static void take_turn() {
    scheduler_tick();
    scheduler_switch_if_due();
}

/** Never ends by itself, but gives up after a while so that a failure does not hang the tests */
static int endless_main(int argc, char **argv) {
    for (int i = 0; i < 100; i++) take_turn();
    survived = true;
    return 0;
}

static struct program endless = { .name = "endless", .main = endless_main };

/** Waits for a process that never ends */
static int waiter_main(int argc, char **argv) {
    scheduler_wait(scheduler_spawn(&endless, 0, NULL));
    take_turn();
    survived = true;
    return 0;
}

static struct program waiter = { .name = "waiter", .main = waiter_main };

static void test_interrupting() {
    CHECK(!scheduler_interrupt_foreground());
    survived = false;
    pid_t pid = scheduler_spawn_foreground(&endless, 0, NULL);
    CHECK(scheduler_interrupt_foreground());
    CHECK(scheduler_wait(pid) == INTERRUPTED_EXIT_CODE);
    CHECK(!survived);
    CHECK(!scheduler_interrupt_foreground()); // it has ended

    pid = scheduler_spawn_foreground(&waiter, 0, NULL);
    take_turn(); // lets it start waiting
    CHECK(scheduler_interrupt_foreground());
    CHECK(scheduler_wait(pid) == INTERRUPTED_EXIT_CODE);
    CHECK(!survived);

    // Processes in the background are left alone
    pid = scheduler_spawn(&endless, 0, NULL);
    CHECK(!scheduler_interrupt_foreground());
    CHECK(scheduler_wait(pid) == 0);
    CHECK(survived);

    // A process that ended by itself is not in the foreground anymore
    pid = scheduler_spawn_foreground(&child, 5, NULL);
    CHECK(!scheduler_interrupt_foreground());
    CHECK(scheduler_wait(pid) == 5);
}

/** Runs more detached processes than there are process slots */
static void test_detached() {
    for (int i = 0; i < 5000; i++) {
        pid_t pid = scheduler_spawn(&child, i, NULL);
        CHECK(pid != 0);
        scheduler_detach(pid);
    }
}

static void test_shell() {
    CHECK(program_search("echo", 4) == program_get(1));
    CHECK(program_search("echoes", 4) == program_get(1)); // only the first 4 characters count
    CHECK(program_search("ech", 3) == NULL && program_search("echoes", 6) == NULL);
    CHECK(program_search("", 0) == NULL);

    CHECK(shell_run("", 0) == 0);
    CHECK(shell_run("  \t", 3) == 0);
    CHECK(shell_run("helloworld and more", 10) == 0); // prints Hello, world!
    CHECK(shell_run("helloworld &", 12) == 0); // prints Hello, world!
    CHECK(shell_run(" & ", 3) == 0);
    CHECK(shell_run("missing", 7) == -1); // prints missing: not found
    size_t heap_size = current_heap->size;
    for (int i = 0; i < 5000; i++) CHECK(shell_run(" ", 1) == 0);
    CHECK(current_heap->size == heap_size); // nothing leaked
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
    test_calloc();
    test_map();
    test_processes();
    test_switching();
    test_interrupting();
    test_detached();
    test_shell();

    prints(failures == 0 ? "All tests passed\n" : "Some tests failed\n");
    return failures != 0;
}
