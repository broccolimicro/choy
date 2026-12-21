# Development

Use the [build commands](../README.md#build-and-test) from the library
root. The [Makefile](../Makefile) selects C++20 and expects sibling
checkouts of arithmetic, boolean, parse and common. The archive target builds local
objects. The test executable links the sibling archives and GoogleTest.

## Run the suite

If GoogleTest has not been built, configure it once.

```sh
cmake -S ../../googletest -B ../../googletest/build
cmake --build ../../googletest/build
make tests
./test
```

For another checkout, pass `GTEST=/path/to/googletest` to Make. It expects
headers and the test entry point under `googletest/` and libraries under
`build/lib/` relative to that path.

| Test source | GoogleTest filter | Coverage |
| --- | --- | --- |
| [program_test.cpp](../tests/program_test.cpp) | `ProgramTest.*` | Type creation, global interfaces, lookup and access |
| [symbol_test.cpp](../tests/symbol_test.cpp) | `ScopeTest.*:SymbolTableTest.*` | Scope hierarchy, declaration conflicts and shadowing |
| [expand_test.cpp](../tests/expand_test.cpp) | `ExpandTest.*` | Leaf, branch, root and empty registration |
| [project_test.cpp](../tests/project_test.cpp) | `ProjectSave.*:ProjectLoad.*:Compilation.*` | Export scope, artifact recovery and direct linker and pass callbacks |

For example, run `./test --gtest_filter='ExpandTest.*'` to check expansion.

The project tests use small registered formats and invoke callbacks directly.
They leave host format compatibility, technology selection and pass planning
to separate checks. For integration work, trace the
[host build](architecture.md#follow-a-build) and inspect the actual
generated files. The two missing-return warnings in [pass.cpp](../bok/pass.cpp)
concern paths outside these tests.

## Coverage

`make coverage` cleans local build products, rebuilds with coverage flags,
runs the suite and generates `coverage_report/` using lcov and genhtml.
The target continues after test failures. Check the test output directly.
Clean and rebuild when switching back to the normal compiler flags.
