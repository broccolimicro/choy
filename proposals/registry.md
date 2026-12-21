# Program registry and specialization

[Decisions 1, 8 and 9](../docs/decisions.md) · [Questions 8 and 9](questions.md) · T01–T03

## Resolve names in context

Give each Resolver a Program reference and the referring module's type ID.
[Modules as types](modules-as-types.md) describes how named lookup selects
an owner and overload set. For `geometry.distance(a, b)`, the module type
qualifies the name. Only `a` and `b` reach the selected function. An
instance method also receives its object.

Keep type and term template registries separate from concrete entries.
For `geometry.Vector<8>`, preserve the selected template declaration
through invocation even if the caller declares its own Vector. Register
concrete declarations directly. A declaration without its own parameters
can still depend on parameters of an enclosing template.

Within each module, check templates first. For `Vector<N=8>`, both
`Vector` and `Vector<8>` select the same specialization. An existing
`Vector<16>` must never become the default just because it was registered
first. Apply the same rule to calls before matching concrete overloads.

Check independent concrete declarations before committing to a template
match. If the same module also declares a concrete `Vector`, report
`Vector` as ambiguous. A cached specialization of the matching template
counts only once. Apply the same check to calls with matching inputs.

## Give a resolved call one identity

Return the [program-wide term ID](../docs/program.md#keep-track-of-identity)
from the proposed `TypeSet::specializeTerm`. Use the same ID for `termInputs`, `termOutputs`
and execution. Audit callers that index module vectors directly.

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
