# Architecture

The host owns a [Project](../bok/project.h) and a [Program](../bok/program.h).
It passes the program to project operations so that loaders and writers
share the same identifiers as compilation passes.

```text
Project                              Program
  imports and sources                  types
  dialects and filetypes  -- load -->  modules
                                         type IDs
  technology settings     <-- save --    terms
                                           declaration
                                           local symbol table
                                           variants
                                             definition and metadata
                                             parent and children
```

## Follow a build

In the enclosing Bok checkout, start at `bin/ckt/src/build.cpp`. The
following steps cross the boundary between the executable and this library.

1. The host registers dialects and extensions in `bin/ckt/src/format.cpp`.
   It creates a program and calls `loadGlobalTypes` before loading user code.
2. The host calls `inclFile` for paths and `incl` for modules. With no
   explicit selection it requests the project's own module.
3. [Project::load](../bok/project.cpp) reads the imports. A file's loader
   creates or finds program objects and returns term IDs. The project uses
   those IDs to look for other representations already on disk.
4. The host selects the whole program, a module found from a file path or
   terms returned by `Program::findTerms`. A missing requested term produces
   a diagnostic before the host hands work to its builder.
5. The builder runs language-specific passes. For example, a pass reads an
   HSE graph and attaches production rules to the same term. The [compilation
   guide](compilation.md) follows that operation in detail.
6. `Project::save` walks the program and dispatches to registered writers.
   The [file guide](project.md) explains which variants it selects.

## Where to look in the source

| Task | Starting point |
| --- | --- |
| Resolve a name or iterate terms | [Program and Module](../bok/program.cpp) |
| Parse a prototype or construct an artifact name | [Typename and Prototype](../bok/proto.cpp) |
| Compare arguments or declarations | [Instance and Decl](../bok/instance.cpp) |
| Describe data and methods | [Type](../bok/type.h) |
| Find a variable or enumerate its parts | [SymbolTable](../bok/symbol.cpp) and [VariableExpander](../bok/expand.cpp) |
| Attach an implementation | [Term and Variant](../bok/term.cpp) |
| Record analysis results | [Metadata](../bok/meta.h) |
| Register formats and manage files | [Project](../bok/project.cpp) and [parameter helpers](../bok/params.cpp) |
| Inspect the unfinished planning API | [PassManager](../bok/pass.cpp) |

For an example that uses only this library, [ExpandTest.Leaves](../tests/expand_test.cpp)
builds a module, creates three types, resolves their IDs and verifies five
qualified member names. It bypasses file loading and compilation entirely.
