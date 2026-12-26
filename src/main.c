#include "cli/output.h"
#include "program/environment.h"
#include "program/program.h"
#include "runtime/changes.h"
#include "spisor/allocation.h"
#include "spisor/path.h"

#if defined(_WIN32)
#include <wchar.h>

#include "cli/arguments.h"
#define IS_WINDOWS 1
#else
#define IS_WINDOWS 0
#endif

#define ENTRY_TEXT "spisor looks after this Quill\n"

/** Where Quill keeps its settings: the folder its variable names, or the one it makes in the user's. */
static const spisor_program_home_place HOMES[] = {{"QUILL_HOME", NULL, 0}, {NULL, ".quill", 0}};

/** The home of Quill, and the folder and the file of it that are this loader's. */
typedef struct quill_places {
    char *home;
    char *folder;
    char *entry;
} quill_places;

static char *join(const char *folder, const char *name) {
    const char *segments[2] = {folder, name};
    return folder == NULL ? NULL : spisor_path_join(IS_WINDOWS, segments, 2);
}

/** Fills places, for free_places whatever is answered; 0 with *refusal set, or with it NULL when memory runs out. */
static int find_places(spisor_program *program, quill_places *places, cJSON **refusal) {
    places->home = spisor_program_find_home(program, HOMES, sizeof HOMES / sizeof *HOMES, refusal);
    places->folder = join(places->home, "spisor");
    places->entry = join(places->folder, "entry.txt");
    return places->entry != NULL;
}

static void free_places(quill_places *places) {
    spisor_memory_release(places->entry);
    spisor_memory_release(places->folder);
    spisor_memory_release(places->home);
}

/** Registers the loader with its entry in Quill: whole for an install, or at any other start what is left of it. */
static int register_quill(spisor_program *program, const quill_places *places, cJSON **refusal) {
    runtime_change folder = SPISOR_INIT(runtime_change);
    runtime_change entry = SPISOR_INIT(runtime_change);
    folder.kind = RUNTIME_CHANGE_KIND_DIRECTORY;
    folder.path = places->folder;
    entry.kind = RUNTIME_CHANGE_KIND_FILE;
    entry.path = places->entry;
    entry.content = ENTRY_TEXT;
    const runtime_settled_change changes[] = {{&folder}, {&entry}};
    spisor_program_registration registration = {
        .home = places->home, .root = places->folder, .changes = changes, .change_count = 2};
    return spisor_program_is_registering(program)
               ? spisor_program_register(program, &registration, NULL, refusal)
               : spisor_program_finish_registration(program, &registration, refusal);
}

static int run(int count, char **arguments) {
    static const cli_program SPEAKER = {"quill-loader", NULL, NULL};
    spisor_program *program = NULL;
    cJSON *refusal = NULL;
    quill_places places;
    cli_speak_for(&SPEAKER);
    if (!spisor_program_open(&program, count - 1, arguments + 1, &refusal)) {
        return cli_refuse(refusal);
    }
    int is_registered = find_places(program, &places, &refusal) && register_quill(program, &places, &refusal);
    free_places(&places);
    spisor_program_close(program);
    return is_registered ? CLI_EXIT_DONE : cli_refuse(refusal);
}

#if defined(_WIN32)

int wmain(int count, wchar_t **wide) {
    char **arguments = cli_utf8_arguments(count, wide);
    int code = arguments == NULL ? CLI_EXIT_MISUSED : run(count, arguments);
    cli_free_arguments(arguments, count);
    return code;
}

#else

int main(int count, char **arguments) {
    return run(count, arguments);
}

#endif
