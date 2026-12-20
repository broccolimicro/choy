# Pass planning and recovery

[Decisions 4–6](../docs/decisions.md) · [Questions 3–6](questions.md) · T06, T07

## Find the work required for one choice

The [current pass API](../bok/pass.h) sketches predicates and callbacks.
The [host builder](../docs/compilation.md) still runs the working pipeline.
Prototype the planner alongside it with one HSE example before depending
on it for a build.

Suppose a state assignment needs a conflict analysis and that analysis
needs reachable states. Work backward from the desired action to find
producers of missing facts. Work forward from the current representation
to check that each proposed step is actually enabled. If the analysis
is still valid, reuse it. Leave unrelated analyses out of the plan.

| Check | Example |
| --- | --- |
| Guard on the target variant | The current definition is HSE and has reachable states. |
| Dependency predicate | Every instantiated term has an acceptable implementation. |
| Action after success | State assignment establishes a new guarantee and invalidates old analyses. |

A pass targets one term. When a prerequisite belongs to a child term,
schedule work on that child separately and revisit the parent. Test a
parent with two dependencies where only one is initially ready.

## Track facts that can change

Separate guarantees, analysis payloads and history. An absent guarantee
is false. A completed analysis may have found a violation. The pass
chooses which facts a child inherits and which results are stale.
Start with variant-wide facts. Introduce finer scopes only when an
example needs different facts for two regions, operations or cells.

Distinguish an analysis from a rotation that preserves all choices in
one dialect. Reductions include every dialect change and every narrowing
of choices. Only narrowing warrants a new variant. A required conversion
that leaves every choice open still needs a place to store its result.
Test that case with a parent whose existing children depend on its behavior.

## Avoid unproductive cycles

Compare a canonical representation supplied by each dialect with a
dialect-specific equality check on demand. Canonicalization can be costly.
Equality on dialect and property names alone can merge circuits with
different future choices. Include outstanding obligations and relevant
dependencies when deciding whether a planning state has already been seen.

Try two rotations that undo each other and a third route that reaches the
goal. The planner should find the third route. If a search budget expires,
report incomplete planning separately from an impossible target.

## Recover from partial failure

Checkpoint before execution. Compare a required `INTERFACE` operation with
a checkpoint callback registered on `Dialect`. The first makes the contract
uniform. The second follows existing host registration and lets a dialect
choose its storage. A plain copy of `std::any` may retain shared mutable data.

Force a pass to fail after mutating a shared object, changing metadata,
adding a term and publishing a dependency. Check the original payload,
facts, links and live IDs before trying a sibling alternative. This test
should establish whether a payload checkpoint needs a program-level edit
record. Keep the existing builder usable until failed attempts are isolated.
