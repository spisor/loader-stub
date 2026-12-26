#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cli/output.h"
#include "program/program.h"
#include "runtime/changes.h"

#if defined(_WIN32)
#include <wchar.h>

#include "cli/arguments.h"
#define USER_HOME "USERPROFILE"
#else
#define USER_HOME "HOME"
#endif

#define PATH_SIZE 4096
#define ENTRY_TEXT "spisor looks after this Quill\n"

/** Where Quill keeps its settings, and the folder and the file of it that are this loader's. */
typedef struct quill_places {
    char home[PATH_SIZE];
    char folder[PATH_SIZE];
    char entry[PATH_SIZE];
} quill_places;

static int join(char *joined, const char *folder, const char *name) {
    int length = snprintf(joined, PATH_SIZE, "%s/%s", folder, name);
    return length > 0 && length < PATH_SIZE;
}

static int find_places(quill_places *places) {
    const char *user = getenv(USER_HOME);
    return user != NULL && join(places->home, user, ".quill") && join(places->folder, places->home, "spisor") &&
           join(places->entry, places->folder, "entry.txt");
}

/** Closes the program and says why it stopped; the exit code. */
static int refuse(spisor_program *program, cJSON *refusal) {
    spisor_program_close(program);
    return cli_refuse(refusal);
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
    if (!find_places(&places)) {
        spisor_program_say(program, "the folder of your user is not known: set " USER_HOME);
        spisor_program_close(program);
        return 1;
    }
    if (!register_quill(program, &places, &refusal)) {
        return refuse(program, refusal);
    }
    spisor_program_close(program);
    return 0;
}

#if defined(_WIN32)

int wmain(int count, wchar_t **wide) {
    char **arguments = cli_utf8_arguments(count, wide);
    int code = arguments == NULL ? 2 : run(count, arguments);
    cli_free_arguments(arguments, count);
    return code;
}

#else

int main(int count, char **arguments) {
    return run(count, arguments);
}

#endif
