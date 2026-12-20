# Program registry and specialization

[Decisions 1, 8 and 9](../docs/decisions.md) · [Questions 8 and 9](questions.md) · T01–T03

## Give a resolved call one identity

Today a [TermId](../bok/instance.h) walks through a module and its term
vector. Arithmetic expects an integer from `TypeSet::resolveTerm` that it
can later pass to `termInputs`, `termOutputs` and the execution interface.
A module-relative index can identify unrelated terms in different modules.

Follow the [type registry](../docs/program.md#keep-track-of-identity)
for terms. Store term definitions in Program, list their IDs in each
module in declaration order and keep the owning module on each term.
Use Program's creation and lookup functions throughout the migration.
Audit callers that index module vectors directly.

Before replacing TermId, separate module selections from term lookup.
Use VariantId for a term and its local variant index. Arithmetic resolves
the term and compilation selects an implementation.

Append declarations throughout a compilation. Keep IDs across insertions
and reacquire references afterward.

## Follow a template call

1. Find the declaration in the selected namespace. Distinguish a local
   name from an explicitly requested global built-in.
2. Resolve the receiver, concrete template parameters and ordered argument
   types. An ambiguous request must leave existing declarations intact.
3. Find or create a specialization separate from its template. Repeating
   an identical request should recover the same ID within this compilation.
4. Retrieve input and output signatures from that ID. Multiple outputs
   become an anonymous tuple in declaration order at the expression boundary.

For numeric results, `resolveNumeric` receives a family selector and an
encoding. Adding two words can require a wider result. Compare storing an
arithmetic Signature on each specialization with reconstructing it from
canonical parameters. The former simplifies queries and the latter avoids
duplicating derived information. Decide how numeric families share IDs
before relying on integer equality alone. Physical lowering stays with
the dialect.

## Validate before migrating callers

Start with two modules whose first terms have the same name. Exercise
overloads, a local built-in shadow, two specializations and a tuple result.
Grow storage between resolution and execution. Check that the same ID
still selects the same body, and that ambiguous queries create nothing.
Compare module iteration and exported names with the existing implementation.

Keep the existing accessors as the migration boundary. Switch their storage
before changing consumers. If identity checks fail, revert the storage
change together and retain the tests. Avoid maintaining two writable
registries during migration.
