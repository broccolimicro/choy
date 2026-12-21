# Program and names

A [Program](../bok/program.h) owns a vector of modules. Each module is a
namespace containing types and terms. It also stores alias pairs and an
`isTech` flag. The current type lookup searches type names directly and
does not follow those aliases.

## Resolve a type

A new program starts without a global module. Calling `loadGlobalTypes`
once installs the interfaces `wire`, `bool`, `ufixed`, `fixed` and `chan`.
Subsequent calls return immediately while the global index is set.

The following describes current behavior. [B02, B03 and B05](../BUGS)
track differences from the [lookup rules](decisions.md#9-naming-and-storage).

For `findType("", "wire", current)`, the global module takes precedence
over a local type with the same name. An explicit module name restricts
lookup to that module. Check `typeValid` before indexing `types` on an
untrusted result.

[Type](../bok/type.h) inherits its name, parameters and data members from
`arithmetic::Type`. Bok adds the owning module, kind and method declarations.
Both factories start with empty parameters. `typeOf` constructs a regular
type and `interfaceOf` constructs
an interface with methods and no data members. The method bodies live on terms.

Use `memberCount(type)` to count direct data members and
`resolveMember(type, "data")` to find the zero-based position in
`types[type].members`. An array counts as one member. Methods are excluded.
A missing name returns `-1`. An invalid type ID yields zero members and
no match, so use `typeValid` to distinguish it from an empty structure.
Use `memberType(type, position)` to retrieve the declared signature,
including array dimensions and numeric encoding. An invalid type ID or
position returns an `UNKNOWN` signature.

`findInstance` currently wraps a looked-up ID and dimensions in a named
`TYPE` signature. A missing type yields an empty signature. Classification
of built-ins and numeric specialization are still pending in T14.

## Resolve a term

[Typename and Prototype](../bok/proto.h) hold textual names. A prototype
can carry a module, receiver, argument types and dimensions, argument
hash and variant selection. For example, `geometry.Point::translate(fixed,fixed)@2`
names a method and requests a variant.

1. `findDecl` resolves receiver and argument names into a [Decl](../bok/instance.h).
   A declaration can also store a return type. A prototype supplies no return type.
2. `findTerms` returns matching IDs. Unqualified term lookup tries the
   global module first and falls back to the supplied current module.
   The prototype overload passes the current index to term lookup but
   calls `findDecl(proto)` without it. Take care with local argument types.
3. The resulting IDs select terms. The prototype's variant number is not
   applied by this search. Select and validate a variant separately.
4. `getPrototype` reconstructs module, receiver, name and argument type
   information from a term. It does not restore a selected variant number.

### How matching works

[Declaration comparison](../bok/instance.cpp) first checks receiver and
name. If both declarations specify their arguments, it compares the
ordered signatures, including array dimensions. Argument names, defaults
and return types do not distinguish overloads. Otherwise, two available hashes must match.
With less information, several declarations can match the same query.

Use `Program::createType(mod, type)` and `Program::createTerm(mod, term)`
to append declarations. Both return complete IDs. The integer-module
overloads of `findType` and `findTerms` search only that module. For example,
`prog.findType(prog.global, "wire")` looks up the built-in directly.

Use `findTerms` to inspect all candidates. [Program::getTerm](../bok/program.cpp)
creates a missing term, warns and takes the first of multiple matches,
and can replace an incomplete declaration with a qualified one.
Similarly, `getModule` creates a missing namespace and `findModule` only searches.

## Keep track of identity

| Handle | Index path |
| --- | --- |
| Integer type ID `t` | `types[t]` |
| `int m` | `mods[m]` |
| Integer term ID `id` | `terms[id]` |
| `VariantId{id, v}` | `terms[id].variants[v]` |

Program owns separate append-only registries for types and terms. Each
module lists their IDs in declaration order. For example, the first term
in module `m` is `terms[mods[m].terms.front()]` when the list is nonempty.
Use `types[t].mod` or `terms[id].mod` to recover the owning module.
A qualified free function still has `recv == -1`. Its prototype selects
the namespace independently of the receiver.

A missing ID uses -1. Zero is valid in every registry. Validate external
IDs with `modValid`, `typeValid`, `termValid` or `varValid`. Use `varAt`
to follow a term ID and its local variant index together.

## Walk the registry

Iterate `prog.terms` directly for registration order across all modules.
If registration alternates between A, B and A, a global walk visits A's
first term, B's first term and then A's second term. A module walk follows
that module's own declaration order.

```cpp
for (const auto &term : prog.terms) {
    prog.print(term);
}

for (int id : prog.mods[m].terms) {
    prog.print(prog.terms[id]);
}
```

An index belongs to a particular program. Appending entries preserves
existing IDs but can invalidate references. Keep IDs across registration
and look up the objects again afterward.
