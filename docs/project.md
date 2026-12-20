# Projects and files

[Project](../bok/project.h) implements the parser registry and stores paths,
imports, pending sources, dialects, formats and technology settings.

## Locate inputs

Construction searches upward from the working directory for `bok.mod`,
falling back to that directory if no project is found. The conventional
paths are `src/` for local sources, `dep/` for dependencies, `build/` for
generated files and `debug/` for debug output. The host can choose other
debug paths.

`incl` maps the project module and its descendants into `src/` and other
module names into `dep/`. `inclFile` accepts paths and translates paths
under those trees into module imports. Missing imports produce diagnostics.
The current [implementation](../bok/project.cpp) leaves `vendor` and `tidy`
empty. Dependency installation and cleanup are outside this loading path.

## Register a format

Register a dialect with `pushDialect` before adding its extensions with
`pushFiletype`. Registration rejects duplicate keys. A new extension is
attached to a dialect only if the dialect already exists. A dialect can
supply parser, definition loader and dependency linker callbacks.

These examples come from the enclosing checkout's `bin/ckt/src/format.cpp`.

| Extension | Dialect | File organization |
| --- | --- | --- |
| .bok | General source | Module |
| .cog, .astg | func | Term |
| .gc | struct | Term |
| .cogw, .astgw | proto | Term |
| .prs | circ | Term |
| .spi | spice | Module |
| .v | verilog | Term |
| .gds | layout | Project |

Callbacks are optional. For example, the Verilog registration supplies
a writer only. GDS supplies a loader and writer without a text parser.

## Read, load and recover generated files

`read` selects a filetype by extension and creates a `Source` with its
path, module, source flag, tokenizer and optional syntax. If a reader is
registered it receives the file contents. A directory scan considers
recognized regular files directly inside it. A directly requested file
with an unknown extension produces an error.

`load` reads imports and takes pending sources from the back of the list.
A filetype loader receives the project, program and source. For every
returned term ID the project searches for loadable build artifacts.
It queues each discovered path once per load and marks it as generated.
The search checks existence. It does not establish freshness or a
dependency order.

The [planned loader](decisions.md#10-projects-and-persistence) first
discovers declarations across modules, then resolves references, then
constructs implementations in dependency order. If A instantiates B,
the loader can read A first and still build B before A. This supports
forward references while keeping recursive hardware instantiation illegal.

The [persistence plan](decisions.md#10-projects-and-persistence) moves
incremental storage to a local SQL database. The current build directory
still serves both caching and delivery.

## Save generated variants

Use `save(program)` for all non-technology modules. Use `saveModule(program, m)`,
`saveTerm(program, term)` or `saveVariant(program, id)` for a narrower scope.
Invalid selections return false. Writers receive the selected `VariantId`. The
term walk starts at variant zero and follows child links. A parent with
a direct child of the same dialect is skipped for export. Independent
roots beyond variant zero are outside that walk. Direct variant export
skips source variants and selects the dialect's first available writer.

| Level | Name below the corresponding build directory |
| --- | --- |
| Term | `getPrototype(id.term).mangle(false)` plus the extension |
| Module | `module.<ext>` |
| Project | `project.<ext>` |

[Prototype mangling](../bok/proto.cpp) can include an argument hash to
distinguish overloads. A term filename does not give every variant its
own path. The term walk also ignores individual save return values, so
a successful traversal alone cannot confirm that each file was written.

## Technology and embedded parameters

`setTech` accepts a technology name and arguments. A bare name uses
`BOK_TECH` or the platform default, `//` starts at the project root,
`./` uses the working directory and absolute paths are supported.
The default cell library is `cells` under the selected technology directory.
`Tech::def` holds a host-specific object accessible through `as<T>()`.

The separate [parameter helpers](../bok/params.cpp) read and write
`!bok` directives containing key/value pairs. The reader keeps the
first occurrence of a key. For a quoted argument its substring length
can retain the closing quote. Verify quoted values before relying on
a lossless round trip.
