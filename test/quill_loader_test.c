#include "host_fixture.h"
#include "old_starter.h"

/**
 * @file
 * The loader as a user meets it: stored from a catalog by an install, started to register itself, and started again by
 * its command. Every folder, the PATH included, is one of the test's own.
 */

#define LOADER "quill-loader"
#define EDITOR "quill" EXECUTABLE_ENDING
#define EDITOR_EXIT_CODE 7
#define REFUSED_EXIT_CODE 1
#define NOT_FOUND "Quill was not found on your PATH"
#define WAIT_MILLISECONDS 120000

/** What host.json says beside the id, version and label, as the fixture takes it: without the braces. */
static char *manifest_members(void) {
    static const char *const NAMED[] = {"id", "version", "label"};
    size_t length = 0;
    spisor_read_outcome outcome = SPISOR_READ_FAILED;
    char *text = (char *)spisor_read_file_reporting(HOST_JSON_PATH, &length, &outcome);
    cJSON *manifest = text == NULL ? NULL : cJSON_Parse(text);
    CHECK(manifest != NULL);
    for (size_t index = 0; index < sizeof NAMED / sizeof *NAMED; index++) {
        cJSON_DeleteItemFromObjectCaseSensitive(manifest, NAMED[index]);
    }
    char *members = cJSON_PrintUnformatted(manifest);
    members[strlen(members) - 1] = 0;
    memmove(members, members + 1, strlen(members));
    cJSON_Delete(manifest);
    spisor_memory_release(text);
    return members;
}

static void list_built_runtime(install_base *base) {
    size_t length = 0;
    spisor_read_outcome outcome = SPISOR_READ_FAILED;
    char *declaration = (char *)spisor_read_file_reporting(RUNTIME_DECLARATION_PATH, &length, &outcome);
    cJSON *item = catalog_item(base, "runtime", "library", NULL, "1.0.0");
    list_file(base, item, "runtime", "1.0.0", "library.json", declaration, 1);
    list_platform_copy(base, item, "runtime", "1.0.0", RUNTIME_BINARY_NAME, RUNTIME_PATH);
    spisor_memory_release(declaration);
}

static void list_quill_loader(install_base *base) {
    char core[256];
    char *members = manifest_members();
    snprintf(core, sizeof core, "%s/%s", runtime_platform_key(), WEIVEL_CORE_NAME);
    list_native_program(base, LOADER, "1.0.0", "Quill", QUILL_LOADER_PATH, members);
    list_platform_copy(base, cJSON_GetObjectItemCaseSensitive(base->items, LOADER), LOADER, "1.0.0", core,
                       WEIVEL_CORE_PATH);
    cJSON_free(members);
}

static void start_quill_world(host_world *world) {
    start_world_at(world, "quill", "walk");
    expect_scratch_places(world);
    list_native_spisor_host(&world->base, "1.0.0");
    list_built_runtime(&world->base);
    list_quill_loader(&world->base);
    write_catalog(&world->base);
}

static void expect_run(program *run, int code, int expected, const char *said, const char *label) {
    if (code != expected || (strstr(run->out, said) == NULL && strstr(run->err, said) == NULL)) {
        fprintf(stderr, "%s: answered %d, expected %d and \"%s\":\n%s\n%s\n", label, code, expected, said, run->out,
                run->err);
        check_failures++;
    }
    program_free(run);
}

static void expect_install(host_world *world, const char *said, const char *label) {
    char *index = index_path_of(&world->base);
    const char *arguments[] = {"install", "--catalog", index, "--host", LOADER, NULL};
    program run;
    world_start(world, &run, SPISOR_HOST_PATH, arguments, NULL, 1);
    int code = program_finish(&run, WAIT_MILLISECONDS);
    expect_run(&run, code, 0, said, label);
    spisor_memory_release(index);
}

static void expect_command(host_world *world, int expected, const char *said, const char *label) {
    const char *arguments[] = {LOADER, "open", "two words", "--flag", NULL};
    program run;
    int code = run_starter(world, &run, arguments);
    expect_run(&run, code, expected, said, label);
}

static void put_editor(const host_world *world) {
    char *path = runtime_joined(world->bin, EDITOR);
    copy_file(QUILL_PATH, path);
    spisor_memory_release(path);
}

static void take_editor_away(const host_world *world) {
    char *path = runtime_joined(world->bin, EDITOR);
    CHECK(remove(path) == 0);
    spisor_memory_release(path);
}

static void expect_entry(const host_world *world) {
    char *text = text_in(world->base.user, ".quill/spisor/entry.txt");
    check_text(text, "spisor looks after this Quill\n", "the entry in Quill");
    spisor_memory_release(text);
}

int main(void) {
    host_world world;
    start_quill_world(&world);
    expect_install(&world, NOT_FOUND, "an install without Quill");
    put_editor(&world);
    expect_install(&world, LOADER, "an install beside Quill");
    expect_entry(&world);
    expect_command(&world, EDITOR_EXIT_CODE, "[two words][--flag]", "the command");
    take_editor_away(&world);
    expect_command(&world, REFUSED_EXIT_CODE, NOT_FOUND, "the command once Quill is gone");
    finish_world(&world);
    return check_failures == 0 ? 0 : 1;
}
