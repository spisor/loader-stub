# loader-stub

The smallest loader for spisor, for an invented application, to copy when you write your own.

# loader-stub

A loader starts an application for the user, with the plugins they enabled for it. This is the smallest one spisor
has to offer, written for an invented application, Quill, with the command `quill-spisor`. Copy it when you write your own.

## What it does

- An install starts it with `register`. It finds Quill on the `PATH` and Quill's home (`QUILL_HOME`, else `.quill` in the
  user's folder), registers itself with its command, and writes its entry, one file in that home. Where Quill is not on
  the `PATH`, it tells the install so, which then counts as done.
- `quill-spisor` starts it with `open`. It does what an install left undone, opens the layers the user's plugins run in,
  runs Quill with the user's words unchanged, keeps the layers for as long as Quill runs, and exits with Quill's code.

## What it leaves out

Add what your application needs. Each of these is offered by `spisor/library`:

| not here | where it is |
| --- | --- |
| a front door, the plugin your application talks to | `frontDoor` in `host.json`, then `spisor_program_layers_door` |
| waiting for what a plugin offers | `spisor_program_layers_look` |
| variables you set for your application, so that a start inside it can undo them | `spisor_program_find_users_environment`, `spisor_program_add_launch_note` |
| pages in the terminal | `program/pages.h`, and `pages` in `host.json` |
| the actions of plugins | `spisor_program_action` |

## Copy it

1. Copy the repository and check out what `repo.json` pins, each at its `path` and `commit`.
2. In `host.json` set your loader's `id`, `label` and `commands`. A command must not have the name of your application's
   program, or the loader finds itself.
3. In `src/main.c` set the names at the top, the places of your application's home and the changes of your entry.
4. In `test/` rename Quill to your invented stand-in and check the entry you write.
5. Build and test:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build --output-on-failure -C Release
```

`-DQUILL_LOADER_TESTS=OFF` builds the loader alone.

To publish it, stage the program with `host.json` and the shared libraries of `weivel/core` and `weivel/standard` by
`stage-bundle native-host`, and list the folder with `spisor-host catalog build --host`. Both tools are built by
`spisor/library`, not by this repository.

## The parts

- `host.json` says what the loader is: its id, its name for the user, its commands and the libraries it runs with.
- `src/main.c` is the loader.
- `CMakeLists.txt` turns on `SPISOR_PROGRAM` and links `spisor_program` and `spisor_allocator`.
- `test/quill.c` is Quill itself, a program that prints its words. `test/quill_loader_test.c` installs the loader from a
  catalog into folders of its own with the host proof kit of `spisor/library`, and starts it by its command.
- `repo.json` pins what stands in `siblings/`.

## License

[![MIT License](https://img.shields.io/badge/License-MIT-blue.svg)](LICENSE)
