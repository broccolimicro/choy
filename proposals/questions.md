# Questions for the maintainer

The numbers refer to the original discussion. Recommendations here are
proposals. Resolve one section at a time and retire answered questions.

## 2. Refinement and selection

- 2.5 Which objective selects among same-dialect variants, and who breaks ties?
- 2.8 Which environment must refine which when replacing a specification with an implementation?
- 2.9 Which observations must cosimulation preserve when a slack-elastic system permits changes in slack?
- 2.10 Who proves that a surrounding circuit meets a new environmental assumption?

Consider a stage that inserts buffering and requires a stronger timing
assumption. Treat permission to change slack and satisfaction of the
timing assumption as two separate checks.

## 3. Dialects

- 3.5a Should checkpointing use an `INTERFACE` contract or a callback registered on `Dialect`?
- 3.7 What is the smallest interface that lets Bok coordinate dialects?

Copying `std::any` can leave mutable objects shared through pointers.
Compare both options with a payload containing shared state. After a
failed pass, check that rollback restores the original contents.

## 4–6. Passes and metadata

- 4.6a How should a choice-preserving dialect change store its result when the input already has children?
- 5.1 Should dependency resolution plan analyses and rotations separately from reduction search?
- 5.7 What must a checkpoint cover when decomposition creates new terms or changes dependencies?
- 5.8–5.9 Can dialect-specific comparisons detect cycles without universal canonicalization?
- 6.3 Which existing analyses need properties below variant granularity?
- 6.4 Must every mutating pass explicitly invalidate analyses on its input?
- 6.6 Which metadata can survive serialization and which must be recomputed?
- 6.8 Should search retain all Pareto-optimal alternatives, including those ranked by estimates?

## 8. Arithmetic and types

- 8.4 How should built-in interfaces and their concrete implementations be registered?
- 8.6 Should numeric specializations share a family ID or have distinct IDs?
- 8.7 At TypeSet integration, compare ways to recover numeric encoding fields from a type ID.
- 8.11 What correspondence between a compound variable and lowered wires must survive translation?

Arithmetic's TypeSet::resolveNumeric receives a family selector and an
encoding. A sum may need a wider result than either operand. Consider
keeping width, offset, radix and signedness in the concrete specialization's
arithmetic Signature and indexing that record from Bok. This avoids a
second mutable copy on Type. Physical encoding remains a lowering concern.

## 9. Storage

- 9.3 Is deletion during compilation needed, and how would live IDs be protected?
- 9.5 How can a mangled argument hash support reliable lookup without requiring all declarations up front?

## 10. Persistence

- 10.3 How should cached descendants respond to changes in referenced terms or technology outside their ancestry?
- 10.8a Should package import cycles be allowed when hardware instantiation is acyclic?
