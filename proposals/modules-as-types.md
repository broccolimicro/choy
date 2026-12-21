# Modules as types

[Decisions 8 and 9](../docs/decisions.md#9-naming-and-storage) govern this
proposal. The companion in arithmetic is
`lib/arithmetic/proposals/unified-lookup.md`. The [registry proposal](registry.md)
covers specialization caches and numeric families.

## One hierarchy over flat registries

Today [Program](../bok/program.h) owns a separate vector of modules.
A module lists registered type and term IDs and stores alias pairs and a
technology flag. [Type](../bok/type.h) has data members and method
declarations. The existing [lookup paths](../docs/program.md) disagree
with the desired local-first order in some cases.

A module can instead be a kind of type alongside ordinary types and
interfaces. Its type ID names the namespace directly. The global module
is the root. Each other type and each term has one owner type ID.
The following example shows ownership, not physical containment.

```text
global
├── fixed                         type template
└── geometry                      module type
    ├── Point                     type
    │   ├── x, y                  data fields
    │   └── distance              instance method overloads
    ├── Vector                    type template
    │   └── Element               alias depending on width
    └── distance                  module function overloads
```

Keep concrete types and terms in their append-only registries. A possible
layout adds separate template registries and a flat overload set registry.
Store owner IDs on registered declarations. A module ID now indexes
`Program::types`. Keep an ordered index of module IDs if project traversal
needs it. This avoids rebuilding a second representation of the namespace
as a constant structure whenever another declaration appears.

Owners can expose nested types, aliases and method names. Keep ordered
data fields in `arithmetic::Type::members`. A module has zero data fields.
Adding a method to Point must leave its two field indices, constructor
arity and physical layout unchanged. Interfaces still need their required
method declarations before an implementation exists.

## Resolve a name once

A Resolver holds the Program and the referring module's type ID. Use
the same lookup for unqualified calls, qualified names and data fields.

| Request | Where Bok looks | Result |
| --- | --- | --- |
| `distance(a,b)` | Current module, then global if absent | Overload set |
| `geometry.distance(a,b)` | Geometry only | Overload set |
| `point.distance(b)` | Point only | Overload set |
| `point.x` | Point only | Field signature and position |
| `geometry.Vector<8>` | Geometry only | Template ID, then concrete type ID |
| `Vector<8>.Element` | Specialized Vector only | Underlying alias signature |

An explicitly selected global module also uses ordinary qualified lookup.
If local `f(int)` shadows global `f(bool)`, calling `f(true)` fails locally.
A wrong kind, ambiguous match or invalid arguments cannot trigger fallback.
An explicit global call can still reach the built-in. Lookup must distinguish
an absent name from a diagnosed error internally.

Fields, aliases, nested types and callable names share one namespace.
Reject conflicting categories. Group same-named callable declarations
under one overload ID, including a lone non-template function. Preserve
the [template matching rules](registry.md#resolve-names-in-context) for
an independent concrete type and a defaulted template of the same name.
Only the host sees candidates and specialization caches.

## Ownership and execution

An overload set can index template and concrete candidate IDs for one
owner and name. Keep cached specializations associated with their source
declaration so a cache hit never introduces another candidate. A resolver
can implement the proposed arithmetic interface with these operations.

- `resolveMember(receiver, name)` returns a signature and a field position
  when applicable. A receiver of -1 requests contextual lookup.
- `specializeType(templateId, params)` applies defaults in declaration
  context and returns a concrete signature.
- `specializeTerm(overloadId, params, args)` matches explicit arguments
  in order and returns one concrete term ID.

The owner selects a namespace. The selected term determines the runtime
inputs reported by `termInputs`. For `geometry.distance(a,b)`, pass only
the two points. For `p.distance(b)`, pass `p` once before `b`. A static
method takes no object. Keep the receiver distinction explicit wherever
ownership alone is insufficient.

A conversion to `Vector<8>` uses the constructor of that specialization.
Recover the bound width from the host's specialization record, including
defaulted bindings. The constructor takes only the source and returns
exactly the target. Arithmetic retains both the concrete type and term IDs.

## Project and tooling implications

Preserve declaration order within each module as well as global term
registration order. Recover a nested declaration's module through its
owner chain. Preserve technology classification and the project writer's
technology skip. A module remains independently selectable for tools.
Compilation-local IDs cannot replace qualified names in persistent data.

[Project](../bok/project.cpp) currently reads module names for output
paths and walks module terms when saving. The host's comparison,
simulation, display and cell export code also indexes `Program::mods`
or accepts a Module directly. Compare emitted paths, exports and selection
before and after migration. Exercise nested owners and force registry
growth between lookup and use. Keep term and variant references stable.

## Open representation choices

An ordered module index, the alias record format and the storage of
technology metadata are implementation choices. Decide how to expose
receiver requirements to arithmetic and how to request a constructor
through a type alias. A bare type lookup must retain enough context to
diagnose a defaulted template competing with a concrete declaration.
Parameterized modules are a possible extension, outside this change.
