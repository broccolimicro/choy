# Variables

[bok::Instance](../bok/instance.h) is an alias for `arithmetic::Instance`.
It stores a name, a signature and an optional default value. The signature
carries the registered type ID in `type.id` and array dimensions in
`type.bounds`, outermost first. A member, an argument and a local variable all use this
representation. The surrounding container gives the instance its role.

## Find a local name

Each term has a [SymbolTable](../bok/symbol.cpp) with a root scope.
`pushScope` appends a child and makes it current. `define` rejects a
duplicate in the current scope. `find` walks toward the root and returns
the first match, or an unnamed instance with an empty signature if it finds none.

For example, define an outer `x`, enter a child and define another `x`.
The child declaration now wins. After `popScope`, lookup sees the outer
declaration again. The child remains in the scope vector. Popping the
root leaves the current index at -1.

[SymbolTableTest.VariableShadowing](../tests/symbol_test.cpp) exercises
the distinction between a duplicate and a shadowed declaration.

## Enumerate members

[VariableExpander](../bok/expand.cpp) borrows the program. Register the
types to emit, call `start` with a base instance, then call `next` only
while `done()` is false. An explicit stack walks members depth first in
declaration order and joins names with dots.

The [expansion fixture](../tests/expand_test.cpp) constructs a root with
two branches and a final leaf. Each branch has two leaves.

| Registered type | Results for the base instance `rootVar` |
| --- | --- |
| `Root` | `rootVar` |
| `Branch` | `rootVar.branch1`, `rootVar.branch2` |
| `Leaf` | `rootVar.branch1.leaf1`, `rootVar.branch1.leaf2`, `rootVar.branch2.leaf1`, `rootVar.branch2.leaf2`, `rootVar.leaf3` |
| None | No results |

The current walk violates the [expansion rule](decisions.md#8-types-and-arithmetic)
when both parent and child are registered. See [B01](../BUGS).
Registration selects which nodes to emit. After emitting a compound
node, the next search can still visit its children. Registering both
a parent and a child can therefore yield both. The registry does not
track visited nodes or protect against recursive member cycles.

Each result keeps the selected instance's dimensions. The walk neither
enumerates array indices nor accumulates parent dimensions.
