# Loading and persistent builds

[Decisions 9 and 10](../docs/decisions.md) · [Questions 9 and 10](questions.md) · T01, T08, T09, T12

## Construct a program in phases

The [current loader](../docs/project.md) processes pending sources and
discovers generated files by name. A forward reference should work
regardless of directory order. For a processor A using an adder B, try
both source orders and compare the resolved declarations and instances.

1. Discover local packages and external dependencies. The intended
   Go-style workflow uses `bok.mod` to describe dependencies and fetches
   them from Git into `dep/` during compilation. Decide how revisions are
   pinned and how to build offline before enabling automatic fetches.
2. Register declarations across modules, including templates and external
   declarations with no local body.
3. Resolve references and record explicit term dependencies. Diagnose a
   missing declaration separately from a known external term.
4. Construct implementations dependency-first, building B before A.
   Diagnose recursive hardware with the instance path. Whether cycles
   among package imports are acceptable is a separate question.

## Reuse work across runs

Move incremental storage to a local SQL database and leave deliverables
in `build/`. A useful first experiment is a cache holding two same-dialect
implementations of one adder. The next run should recover both even when
module insertion order changes every in-memory ID.

Consider recording the following information together.

| Record | Why keep it? |
| --- | --- |
| Qualified declaration and specialization | Resolve a fresh ID and check a mangled-name match |
| Variant identity, dialect and parent | Recover alternatives and their ancestry |
| Definition or reference to serialized content | Let the dialect reconstruct its own object |
| Source revision, dependency and target information | Decide whether reuse is safe |
| Selected metadata and measurement context | Recover only results that are meaningful in this run |

Do not serialize raw pointers or assume an argument hash uniquely identifies
a term. Compare storing payloads in SQL with storing a reference to immutable
content. The latter requires coordinating file lifetime with transactions.
Which metadata is portable remains open.

## Invalidate and recover

When an ancestor changes, invalidate its cached descendants. Test a tree
with two branches. Updating one branch should invalidate its descendants
without discarding an independent sibling. Changing the root affects both.
Also try a changed technology or referenced child term without changing the
parent source. Until those dependencies can be validated, a conservative
fallback is to rebuild uncertain entries.

A generated file can become a user's source even if the cache is gone.
Use embedded `!bok` information to recover the links needed by the loader.
Test reimport into a fresh project with no database, including overloaded
terms. Decide how to preserve links for formats that cannot embed directives.

Introduce cache reads alongside the existing loader and compare cold and
warm builds. Simulate an interrupted write and an incompatible cache
version. Keep the previous import path available until a clean rebuild
and standalone artifact recovery both work.
