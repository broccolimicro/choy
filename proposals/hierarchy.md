# Hierarchy and heterogeneous targets

[Decisions 3, 7, 8 and 10](../docs/decisions.md) · [Questions 3 and 8](questions.md) · T03, T04, T10, T11

## Two instances, one term

A processor uses an adder on a latency-sensitive path and again on a
less active path. Both instances refer to the same term. The first could
use a fast implementation and the second a compact one. A single
“preferred variant” field on the adder would lose that distinction.

Each dialect owns its instances and its linker understands the mapping
after decomposition or flattening. Bok needs explicit dependencies for
planning. Try recording the terms needed by each parent implementation
and letting the linker associate each use with a selected implementation.
A dependency set can answer whether the parent depends on the adder.
It cannot distinguish the two uses. Determine what the planner needs
from the linker before exposing any dialect-specific instance structure.

Test two uses in separate scopes with the same local name. Flatten one,
then verify that the other still resolves correctly. Reject a cycle of
hardware instances with the offending path. A loop in the behavior of
one process does not create such a cycle.

## Connect representations

Stop expansion at the most abstract supported type. A dialect accepting
an array of channels can keep the array intact. A consumer that understands
individual channels can enumerate the elements and stop there. A wire-level
consumer may need the request, acknowledge and data wires. The translation
must account for parent dimensions and preserve the correspondence needed
by its linker.

The planned `chan<T>` interface describes what is communicated. Protocols
and numeric encodings can differ across a connection. Resolve casts between
custom encodings through conversion terms. Verify the payload and the
communication sequence at the boundary. A numeric conversion alone does
not establish timing compatibility.

## Extend beyond one technology

Start with today's program-wide technology and ordinary technology-cell
terms. Later, consider a system split across an ASIC, an FPGA and a CPU
or accelerator. Let the target constrain legal placements, timing models,
logic families and encodings per region. Include the converters and
communication links in both feasibility checks and cost estimates.

Compare two complete mappings with the same individual component costs
but different transfer costs. Reject a mapping without a compatible link.
Keep the single-backend path available while testing mixed placement.
The [search proposal](search.md) describes how to compare legal alternatives.
