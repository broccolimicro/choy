# Working on Bok

This repository (`lib/bok`) owns the shared program model, project I/O
and compilation interfaces. In a Bok checkout, read `../../AGENTS.md`
for project conventions. The host executable lives in `../../bin/ckt`.
Inspect callers and sibling libraries as needed. Keep edits in this
repository unless the maintainer requests broader changes.

The maintainer reviews and commits each change. Leave changes unstaged,
preserve existing staged work and suggest a very short Git commit message.
When asked what comes next, recommend the smallest independently
verifiable change and explain how to check it.

Use C++20 and tabs. Pair headers and implementations by basename in
`bok/` and include the matching header first. Tests may share headers.

## Resuming work

Confirm the Git root is `lib/bok`. The enclosing Bok checkout and sibling
libraries have separate histories. Check the branch, latest commit and
both staged and unstaged changes. The maintainer may have committed the
previous step between messages.

Recover the last agreed scope from the conversation, then check the
matching [TODO](TODO) and [BUGS](BUGS) IDs against current sources.
A manual reproduction in BUGS may still need a permanent regression test.
Use `bok/` and `tests/` for active sources. Treat `tmp/` as scratch and
`bok/thoughts.md` as historical design notes. For a broader review, follow
the recovery guidance in `../../REPOSITORY-RECIPE.md`.

## Readability and reuse

Trace the closest existing implementation and a real caller before
introducing an abstraction. Keep the order of lookups, mutations and
diagnostics visible. A little duplication is worthwhile when a helper
would hide which steps modify the program.

Treat growing complexity as design feedback. If a change needs repeated
special cases, duplicate state or several new interfaces, revisit the
ownership assumption with a concrete example before expanding the design.

## Start with the relevant contract

[Design decisions and invariants](docs/decisions.md) is the single source
of truth. Read the relevant section first. Record each accepted decision
there in one simple line. Mark agreed but unfinished work **Pending**.
Keep this file focused on workflow, navigation and verification.

- Start with [concepts](docs/concepts.md) for motivation and
  [architecture](docs/architecture.md) for the path through the compiler.
- Compare the [guides](docs/README.md), [proposals](proposals/README.md)
  and actual callers. Check whether the code implements a proposed idea
  or contradicts a documented rule before planning work.
- For unresolved semantics, consult [questions](proposals/questions.md).
  Ask one section at a time with an example, recommendation and tradeoff.
  Retire answered questions after recording the decision.
- Keep reproductions and open investigations in [BUGS](BUGS). Keep
  ordered work and acceptance checks in [TODO](TODO). Preserve issue
  IDs across both files. Reproduce a reported problem before fixing it.
- Update the relevant guide as behavior changes. Retire completed
  proposals while retaining accepted rules. For consumer changes,
  create or update `MIGRATION` with examples and affected callers.
- After several changes, compare the code, tests and docs again. Reorder
  remaining work when the evidence changes the plan.

## Where to look before making a decision

- **Names and lookup (1, 9).** Follow [Program and names](docs/program.md)
  through [prototype parsing](bok/proto.cpp), [declaration matching](bok/instance.cpp)
  and [module lookup](bok/program.cpp). Compare callers of `findTerms`
  and `getTerm` before changing how missing or ambiguous names behave.
- **Types and specialization (7–9).** Compare [Type](bok/type.h) and
  [Program](bok/program.h) with the [registry proposal](proposals/registry.md).
  Check the current `TypeSet` contract in `../arithmetic/arithmetic/type.h`
  and the storage API in `../common/common/index_vector.h`.
- **Variables and hierarchy (7–8).** Trace [variables](docs/variables.md)
  through [scope lookup](bok/symbol.cpp) and [expansion](bok/expand.cpp).
  Read the [hierarchy proposal](proposals/hierarchy.md) before changing
  how dialects link instances or lower compound data.
- **Variants and equivalence (1–3).** Inspect [Term](bok/term.cpp),
  [refinement](proposals/refinement.md) and `verifyImpl` in
  `../../bin/ckt/src/compare.cpp`. Trace parent links and implementation
  links separately.
- **Passes and optimization (4–6).** Read [compilation](docs/compilation.md),
  [pass planning](proposals/passes.md) and [search](proposals/search.md).
  Compare [PassManager](bok/pass.cpp) with the active builder in
  `../../bin/ckt/src/build.cpp`. Follow a real metadata lifecycle in
  `../../bin/ckt/src/pass/hse_to_prs.cpp` and [Metadata](bok/meta.h).
- **Projects and persistence (3, 9–10).** Read [projects](docs/project.md)
  and [persistence](proposals/persistence.md). Trace [Project](bok/project.cpp)
  and [embedded parameters](bok/params.cpp) through the registrations in
  `../../bin/ckt/src/format.cpp` and the relevant loader or writer in
  `../../bin/ckt/src/format/`.

## Review checkpoints

- Keep regression tests enabled even when a known issue causes a failure.
  Report the failure and retain the intended expectation.
- For names, test distinct argument types in order, receivers, local and
  qualified lookup, ambiguous overloads and mangling round trips. Check
  what remains in the program after a failed lookup.
- For storage changes, force growth between lookup and use. Check IDs,
  references, module iteration, parent and child links, and analysis
  objects that hold pointers into definitions.
- For expansion, test a registered parent and child together and verify
  subsequent siblings. Check shadowing separately from member traversal.
- For transformations, check that ancestors remain valid, stale analyses
  are handled and a failed pass leaves no unintended changes.
- For I/O, use a temporary project. Verify emitted paths and contents,
  then reload into a fresh program. Check individual and aggregate
  results, including missing writers and intentional source skips.

## Verification

See [Development](docs/development.md) for setup, filters and coverage.
From this directory in a full Bok checkout, run

```sh
make -C ../common
make -C ../arithmetic
make -C ../parse
make -C ../boolean
make lib
make tests
./test
```

GoogleTest defaults to `../../googletest`. Use `make -B tests` if local
objects may be stale. Run the executable separately. The coverage
target continues after test failures.

Start with [program](tests/program_test.cpp), [scope](tests/symbol_test.cpp)
or [expansion](tests/expand_test.cpp) tests where applicable. Add focused
regressions for uncovered paths. For shared API or format changes, verify
affected downstream callers as well. Report which checks ran, any reused
archives, failures and unverified paths. Distinguish a compile check from
a linked test or a downstream run.
