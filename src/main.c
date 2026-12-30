#include <string.h>

#include "cli/output.h"
#include "cli/refusal.h"
#include "cli/run_command.h"
#include "cli/stops.h"
#include "cli/terminal_question.h"
#include "cli/words.h"
#include "program/environment.h"
#include "program/layers.h"
#include "program/program.h"
#include "runtime/changes.h"
#include "runtime/detect.h"
#include "spisor/allocation.h"
#include "spisor/path.h"

#if defined(_WIN32)
#include <wchar.h>

#include "cli/arguments.h"
#define IS_WINDOWS 1
#else
#define IS_WINDOWS 0
#endif

#define LOADER_ID "quill-loader"
#define COMMAND "quill-spisor"
#define APPLICATION "Quill"
#define APPLICATION_BINARY "quill"
#define DETECT_REVISION 1
#define ENTRY_TEXT "spisor looks after this Quill\n"

/** Where Quill keeps its settings: the folder its variable names, else the one it makes in the user's. */
static const spisor_program_home_place HOMES[] = {{"QUILL_HOME", NULL, 0}, {NULL, ".quill", 0}};

/** The home of Quill, and the folder and the file in it that are this loader's. */
typedef struct quill_places {
    char *home;
    char *folder;
    char *entry;
} quill_places;

static cJSON *refusal_of(const char *message, const char *fix) {
    return cli_refusal(&message, 1, fix);
}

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

/** The whole registration for an install, and at any other start what an install left undone. */
static int register_places(spisor_program *program, const quill_places *places, cJSON **refusal) {
    runtime_change home = SPISOR_INIT(runtime_change);
    runtime_change folder = SPISOR_INIT(runtime_change);
    runtime_change entry = SPISOR_INIT(runtime_change);
    home.kind = RUNTIME_CHANGE_KIND_DIRECTORY;
    home.path = places->home;
    folder.kind = RUNTIME_CHANGE_KIND_DIRECTORY;
    folder.path = places->folder;
    entry.kind = RUNTIME_CHANGE_KIND_FILE;
    entry.path = places->entry;
    entry.content = ENTRY_TEXT;
    const runtime_settled_change changes[] = {{&home}, {&folder}, {&entry}};
    const spisor_program_registration registration = {
        .home = places->home, .requires_command = 1, .root = places->folder, .changes = changes, .change_count = 3};
    return spisor_program_is_registering(program)
               ? spisor_program_register(program, &registration, NULL, refusal)
               : spisor_program_finish_registration(program, &registration, refusal);
}

static int register_quill(spisor_program *program, cJSON **refusal) {
    quill_places places;
    int is_registered = find_places(program, &places, refusal) && register_places(program, &places, refusal);
    free_places(&places);
    return is_registered;
}

/**
 * Where Quill lies on the user's PATH, in *binary for spisor_memory_release, NULL for nowhere; 0 with *refusal set, or
 * with it NULL when memory runs out.
 */
static int find_quill(spisor_program *program, char **binary, cJSON **refusal) {
    *binary = NULL;
    const runtime_detect_definition *detect = spisor_program_service(program, "detect", DETECT_REVISION, refusal);
    if (detect == NULL) {
        return 0;
    }
    runtime_detect_on_path_argument argument = SPISOR_INIT(runtime_detect_on_path_argument);
    runtime_detect_on_path_answer answer = SPISOR_INIT(runtime_detect_on_path_answer);
    spisor_refusal why = SPISOR_INIT(spisor_refusal);
    runtime_variable *variables =
        spisor_program_variables(spisor_program_environment(program), &argument.environment_count);
    argument.binary = APPLICATION_BINARY;
    argument.environment = variables;
    spisor_status status = variables == NULL ? SPISOR_OUT_OF_MEMORY
                                             : detect->on_path(detect->context, &argument, &answer, &why);
    if (status == SPISOR_OK) {
        *binary = spisor_memory_duplicate_text(answer.path);
    } else if (why.detail != NULL) {
        *refusal = refusal_of(why.detail, why.fix);
    }
    detect->release_answer(detect->context, &answer);
    detect->release_refusal(detect->context, &why);
    spisor_memory_release(variables);
    return status == SPISOR_NONE || *binary != NULL;
}

/** An install registers the loader, or is told that Quill is not there, which counts as done until the next install. */
static int answer_install(spisor_program *program) {
    char *binary = NULL;
    cJSON *refusal = NULL;
    int is_done = find_quill(program, &binary, &refusal) &&
                  (binary != NULL ? register_quill(program, &refusal)
                                  : spisor_program_report_missing(program, APPLICATION " was not found on your PATH",
                                                                  "install " APPLICATION ", then this loader again",
                                                                  &refusal));
    spisor_memory_release(binary);
    if (is_done) {
        return CLI_EXIT_DONE;
    }
    spisor_program_refuse(program, refusal);
    return cli_refuse_printably(refusal);
}

static spisor_status say(void *context, const char *line, const char *fix, uint32_t is_passing) {
    if (is_passing) {
        spisor_program_say_passing(context, line, fix);
    } else {
        spisor_program_say(context, line, fix);
    }
    return SPISOR_OK;
}

static spisor_status end_wait_when_stopped(void *context, uint32_t wait) {
    (void)context, (void)wait;
    return cli_stop_code() != 0 ? SPISOR_REFUSED : SPISOR_OK;
}

static void hold_layers(double pid, void *context) {
    spisor_program_layers_hold_for(context, (int64_t)pid);
}

/** Runs Quill with the user's words, the layers lasting as long as it does; its exit code, or that of a refusal. */
static int run_quill(spisor_program *program, spisor_program_layers *layers, const char *binary, int count,
                     char **words) {
    cJSON *arguments = cJSON_CreateStringArray((const char *const *)words, count);
    const cli_child_watch watch = {hold_layers, layers};
    cJSON *refusal = NULL;
    int code = 0;
    int has_run = arguments != NULL && cli_run_command(binary, arguments, spisor_program_environment(program), &watch,
                                                       &code, &refusal);
    cJSON_Delete(arguments);
    if (cli_error_is_terminal()) {
        spisor_program_say_again(program);
    }
    return has_run ? code : cli_refuse_printably(refusal);
}

static int run_in_layers(spisor_program *program, const char *binary, int count, char **words) {
    const runtime_layers_caller caller = {sizeof caller, program, say, end_wait_when_stopped};
    const spisor_program_layers_launch launch = {LOADER_ID, COMMAND, spisor_program_environment(program), 0};
    spisor_program_layers *layers = NULL;
    cJSON *refusal = NULL;
    cli_take_stops();
    spisor_program_layers_outcome outcome = spisor_program_layers_open(program, &launch, &caller, &layers, &refusal);
    int code = outcome == SPISOR_PROGRAM_LAYERS_FAILED ? cli_refuse_printably(refusal) : cli_stop_code();
    if (outcome == SPISOR_PROGRAM_LAYERS_FORMED) {
        code = code != 0 ? code : run_quill(program, layers, binary, count, words);
        spisor_program_layers_close(layers);
    }
    cli_give_stops_back();
    return code;
}

static int start_quill(spisor_program *program, int count, char **words) {
    char *binary = NULL;
    cJSON *refusal = NULL;
    if (!register_quill(program, &refusal) || !find_quill(program, &binary, &refusal)) {
        return cli_refuse_printably(refusal);
    }
    int code = binary != NULL ? run_in_layers(program, binary, count, words)
                              : cli_refuse(refusal_of(APPLICATION " was not found on your PATH",
                                                      "install " APPLICATION ", then open a new terminal"));
    spisor_memory_release(binary);
    return code;
}

/** The program's own words are `register`, which an install starts it with, and `open`, which its command does. */
static int answer(spisor_program *program, int count, char **words) {
    if (spisor_program_is_registering(program)) {
        return answer_install(program);
    }
    if (count > 0 && strcmp(words[0], "open") == 0) {
        return start_quill(program, count - 1, words + 1);
    }
    return cli_misuse("start " APPLICATION " by its command, " COMMAND);
}

static int run(int count, char **arguments) {
    static const cli_program SPEAKER = {LOADER_ID, NULL, NULL};
    spisor_program *program = NULL;
    cJSON *refusal = NULL;
    cli_speak_for(&SPEAKER);
    if (!spisor_program_open(&program, count - 1, arguments + 1, &refusal)) {
        return cli_refuse_printably(refusal);
    }
    int code = answer(program, count - 1, arguments + 1);
    spisor_program_close(program);
    return code;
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
