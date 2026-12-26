#include "proc/shell.h"

#include "stdlib/stdalloc.h"
#include "stdlib/stdio.h"
#include "stdlib/stdstr.h"
#include "proc/process.h"
#include "proc/scheduler.h"

/** The size of the buffer that holds a line, including the null terminator */
#define LINE_SIZE 256

/** Set once the user has asked to leave the shell */
static bool done;

static bool is_space(char c) {
    return c == ' ' || c == '\t';
}

static bool equals(const char *a, const char *b) {
    size_t length = strlen(a);
    return length == strlen(b) && memcmp(a, b, length) == 0;
}

/** Splits the line into words in place, storing a pointer to each in argv. Returns the number of words */
static int split(char *line, char **argv) {
    int argc = 0;
    while (*line != '\0') {
        while (is_space(*line)) *line++ = '\0';
        if (*line == '\0') break;
        argv[argc++] = line;
        while (*line != '\0' && !is_space(*line)) line++;
    }
    return argc;
}

static void print_help() {
    prints("Commands:\n  help\n  exit\nPrograms:\n");
    struct program *p;
    for (size_t i = 0; (p = program_get(i)) != NULL; i++) {
        prints("  ");
        prints(p->name);
        prints("\n");
    }
}

/** Removes an & from the end of the line. Returns false if there is none */
static bool remove_ampersand(char *line) {
    size_t length = strlen(line);
    while (length > 0 && is_space(line[length - 1])) length--;
    if (length == 0 || line[length - 1] != '&') return false;
    line[length - 1] = '\0';
    return true;
}

/** Runs the command or program named by the first argument and returns its exit code.
 * Returns 0 without waiting for a program that runs in the background */
static int run_command(int argc, char **argv, bool background) {
    if (argc == 0) return 0;
    if (equals(argv[0], "help")) {
        print_help();
        return 0;
    }
    if (equals(argv[0], "exit")) {
        done = true;
        return 0;
    }

    struct program *p = program_search(argv[0], strlen(argv[0]));
    if (p == NULL) {
        prints(argv[0]);
        prints(": not found\n");
        return -1;
    }
    pid_t pid = background ? scheduler_spawn(p, argc, argv) : scheduler_spawn_foreground(p, argc, argv);
    if (pid == 0) {
        prints("Failed to start program\n");
        return -1;
    }
    if (background) {
        scheduler_detach(pid);
        return 0;
    }
    return scheduler_wait(pid);
}

int shell_run(const char *str, size_t length) {
    char *line = malloc(length + 1);
    // Words are at least one character long and have a space between them
    char **argv = malloc((length / 2 + 1) * sizeof(char *));
    int code = -1;
    if (line == NULL || argv == NULL) {
        prints("Out of memory\n");
    } else {
        memcpy(line, str, length);
        line[length] = '\0';
        bool background = remove_ampersand(line);
        code = run_command(split(line, argv), argv, background);
    }
    free(argv);
    free(line);
    return code;
}

void shell_main() {
    char line[LINE_SIZE];
    done = false;
    prints("Welcome to sos! Type help to see what you can run\n");
    while (!done) {
        prints("sos> ");
        if (!gets(line, sizeof(line))) {
            prints("\n");
            break;
        }
        shell_run(line, strlen(line));
    }
    prints("Goodbye\n");
}
