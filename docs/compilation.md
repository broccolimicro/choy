# Compilation

A [Term](../bok/term.h) owns a vector of implementations. Each variant
holds a definition, metadata, a parent index (`super`), child indices
(`derived`) and a `fromSource` flag. New variants default to generated.
Parent and child indices stay local to the term. Each entry in `Term::impl`
uses a `VariantId` to select a variant of another term. Pass callbacks
and rotation plans use the same pair.

## Follow an HSE graph into production rules

In the enclosing checkout, `bin/ckt/src/pass/hse_to_prs.cpp` shows how
the host coordinates several operations through a single variant.

1. Check the selected variant's dialect for `proto` before retrieving
   its definition with `as<hse::graph>()`. A mismatched reference cast
   throws `std::bad_any_cast`.
2. Record completed state analysis with the `proto.states` flag.
3. Store an encoder under `proto.conflicts`. Later stages can retrieve
   the actual analysis object. The pass also has a path that clears both
   properties when the analyses are invalidated.
4. When production rules are ready, append the result to the same term.

```cpp
id.var = prgm.terms[id.term].createVariant(bok::Variant("circ", pr, id.var));
```

This example uses the flattened API. The host still needs the
[builder and pass migration](../MIGRATION).

The incoming variant index becomes the new variant's parent.
[createVariant](../bok/term.cpp) appends the child index to its parent's
list and returns the new index. The host can continue to SPICE and layout
using the same pattern. Multiple children can share a parent.
`rfindVariant` scans backwards in vector order for a dialect, without
following ancestry or comparing costs.

## Metadata and analysis lifetime

[Metadata](../bok/meta.h) carries a dialect string, named properties and
a cost initialized to infinity. A property can be a flag or a typed value.
`has` checks presence. `get<T>` returns a null pointer for a missing key or
a mismatched type. Both forms of `set` insert into the map. An existing
key keeps its previous value. Use `unset` before replacing a property.

The host decides when an edit invalidates an analysis. In particular,
an analysis that stores a pointer to the definition depends on that
object remaining alive.

## Where the planner stands

The build path in `bin/ckt/src/build.cpp` uses the executable's builder.
The library's [pass API](../bok/pass.h) describes additional machinery.

- `Target` holds named options, flags and progress and debug settings.
- `Predicate` describes a dialect and required property states.
- `Pass` pairs readiness and execution callbacks with guard, dependency
  and action predicates. The readiness callback can populate a watch list.
- `PassManager` refers to a project, target and program. It groups passes
  into reductions and rotations. State vectors describe possible properties
  across the program and a rotation plan records candidate steps.

[pass.cpp](../bok/pass.cpp) implements target settings and checks for
missing manager inputs. The planning and execution loops are commented
out. `planRotations` has no return and `build` falls through for configured
inputs. No definition of `Predicate::eval` appears in the library.
The [pass contracts](decisions.md#5-pass-contracts--pending) define the
predicates. The [open questions](../proposals/questions.md) concern how
to plan and recover from these operations.

## Why the choice matters

Analysis computes information. A rotation changes the representation
within its dialect while preserving every design choice. A pass counts
as a reduction if it changes dialects or narrows the design space.
Selecting a state assignment can therefore be a reduction within HSE.

Creating a variant depends on whether choices were lost. A mandatory
translation that preserves every choice is a reduction, but the dialect
change alone does not justify creating a new variant.

The distinction matters when comparing alternatives. One implementation
might save area while another improves latency. Metadata currently has
only a scalar cost. The planned metric vector lets the compiler express
both observations without deciding how to rank them.
