# loader-stub

The smallest loader for spisor, for an invented application, Quill. It is a starting point to copy when you want spisor
to start and look after an application of your own.

**What works:** the program is built from outside of `spisor/library`, on what that repo offers any other,
`program/`, `cli/` and the public headers of `runtime`. It registers itself when an install starts it, writes its entry,
one file in Quill's folder, and at any other start does what is left of that.

**What does not work yet:** it does not start Quill. That comes with the layers of a session, which `spisor/library` does
not offer yet, and the tests through a whole install come with it.

## The parts

- `host.json` says what the loader is: its id, its name for the user, its commands and the libraries it runs with.
- `src/main.c` is the loader.
- `CMakeLists.txt` turns on `SPISOR_PROGRAM` and links `spisor_program`, `spisor_allocator` and `naula`.
- `repo.json` pins what stands in `siblings/`.
