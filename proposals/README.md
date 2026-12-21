# Architectural and algorithmic proposals

How can Bok choose different implementations for two uses of an adder,
verify that both work in their environments and reuse the results on
the next build? These proposals follow that example from declaration to
deployment. They describe work ahead. [Decisions](../docs/decisions.md)
governs accepted rules, [questions](questions.md) tracks unresolved
choices and [TODO](../TODO) orders the work.

| Proposal | First result to demonstrate | Tracking |
| --- | --- | --- |
| [Modules as types](modules-as-types.md) | Select a module function and an instance method through the same lookup | Registry design |
| [Program registry and specialization](registry.md) | Resolve an overloaded call through arithmetic after growing the program | T01–T03 |
| [Hierarchy and heterogeneous targets](hierarchy.md) | Select two implementations of one term in a single parent | T04, T10, T11 |
| [Refinement and cosimulation](refinement.md) | Produce a trace explaining a failed lowering | T05 |
| [Pass planning and recovery](passes.md) | Find the prerequisites for one reduction and undo a failed attempt | T06, T07 |
| [Design-space exploration](search.md) | Compare search with exhaustive enumeration on a small circuit | T06, T07, T11 |
| [Loading and persistent builds](persistence.md) | Reload two alternatives with different in-memory IDs | T01, T08, T09, T12 |

## How the pieces fit

The registry identifies a term across dialects. The hierarchy tells
the planner where that term is used. Planning finds legal next steps,
search decides which alternatives to explore first, and refinement
checks whether each lowering preserves the required behavior. A cache
can reuse that work only if it can reconstruct the identities, choices
and assumptions on which it depended.

Each proposal suggests experiments and fallback paths. Treat the specific
algorithms, data layouts and APIs as options unless the decision log
already settles them. Move verified behavior into the [guides](../docs/README.md)
as each proposal is completed.
