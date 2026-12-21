# Design decisions and invariants

This is the single source of truth for Bok library design decisions.
Record each accepted rule on one line. **Pending** marks agreed work still
to implement or verify. A pending heading applies until the next heading.
See [open questions](../proposals/questions.md) for unsettled choices and
[BUGS](../BUGS) for observed discrepancies.

## 1. Terms and identity

- A term is the unit of behavioral identity for a function, process or method.
- The implementation determines whether a term is a process or a function.
- A process runs indefinitely and returns no data.
- A function terminates and may return data.
- A term may remain a declaration without an implementation.
- Return types do not distinguish overloads.
- Variants of one term may expose different physical interfaces for different encodings.
- Compilation may introduce new terms through process decomposition.
- **Pending** Owner, receiver, name, template bindings and ordered argument types determine term identity.
- **Pending** Multiple return values form an anonymous tuple in declaration order.

## 2. Variants and refinement

- Each implemented term has one root variant.
- Derivation currently forms a tree with one parent per non-root variant.
- A variant with children may undergo further analysis but its behavior must remain unchanged.
- A term implements another term by directional refinement.
- Implementation requires matching declarations.
- The validity of an environment depends on directional refinement between environments.
- An implementation may introduce environmental assumptions subject to validation.
- **Pending** Cosimulation must establish that lowering preserves the original behavior across the entire state space.

## 3. Dialects

- A dialect identifies one internal representation with a computational model and abstraction level.
- A dialect may correspond to zero, one or several source languages.
- Each dialect uses one concrete representation type.
- Variants store dialect-specific definitions in `std::any`.
- Bok keeps dialect definitions opaque wherever possible.
- Each dialect owns its type system and symbol management.
- CHP, GC and Flow share arithmetic for data-level typing.
- CHP operates on data before state variable insertion.
- HSE operates on wires after state variable insertion.
- Guard semantics reflect the dialect's assumptions about state variable insertion.
- The host registers dialects and filetypes.

## 4. Design space — Pending

- The design space contains all implementations satisfying the specification and current constraints.
- A transformation that narrows the design space is a reduction.
- Every dialect change is a reduction, even when all implementation choices remain available.
- A reduction creates a new variant only when it narrows the available choices.
- A reduction may stay within one dialect, as in state variable insertion.
- A rotation preserves every implementation choice and stays within the current dialect.
- Analysis is a separate pass category from rotation.
- Independent regions of a term may undergo independent reductions.
- The long-term target may combine timing models, encodings, logic families and backends.
- Compilation is complete when the full system can be mapped to the requested backend infrastructure.

## 5. Pass contracts — Pending

- A pass operates on one term at a time.
- The guard describes prerequisites on the selected variant.
- The dependency predicate applies to every instantiated term.
- The action describes guaranteed postconditions including invalidations.
- Checkpoint before executing a pass because failure may leave partial changes.
- Planning considers both available representations and desired results.
- The initial search strategy is branch and bound with heuristic ordering.

## 6. Metadata and objectives

- An absent property is false.
- The pass chooses what each derived variant inherits and what it invalidates.
- **Pending** Track guarantees, analysis results and compilation history separately.
- **Pending** Represent cost as a vector of real-valued metrics.
- **Pending** Estimate costs when feasible without assuming accuracy or precision.

## 7. Hierarchy and instantiation

- Each dialect owns its instance relationships.
- An instance references a term.
- Different instances of one term may use different implementations.
- Hardware instantiation must be acyclic.
- Transformations may introduce, combine, remove or flatten instances.
- Synthesis routines own correspondence across dialects through their linker interfaces.
- Technology cells are ordinary terms in the technology module.
- **Pending** Store explicit term dependencies in the program.
- **Pending** Link incompatible encodings through an appropriate converter.
- **Pending** Casts between custom encoding types call the appropriate conversion term.

## 8. Types and arithmetic

- A data type describes stored data and an interface describes supported behavior.
- Program owns the concrete type and term registries.
- **Pending** A module-scoped Resolver implements arithmetic's TypeSet over Program.
- **Pending** Unqualified names use the referring module as their lookup context.
- **Pending** A module is a registered type with no physical data or separate Module record.
- **Pending** A module expression is a type identifier.
- **Pending** The global module is the root type and has no owner.
- **Pending** Every other type and every term has an owning type ID.
- **Pending** Types, interfaces and modules can declare nested types, aliases and methods.
- **Pending** Fields, aliases, nested types and callable names share one namespace per owner.
- **Pending** Reject name collisions except for overloads and the type template matching rules below.
- **Pending** Methods and aliases occupy no data member positions.
- **Pending** Named lookup returns a signature and a position only for a data field.
- **Pending** Every callable name identifies one overload set, even for a single ordinary term.
- **Pending** Program assigns stable overload set IDs within one compilation.
- **Pending** Specialization selects a term by overload set ID, template values and ordered argument signatures.
- **Pending** Declaration ownership and runtime receiver requirements are independent.
- **Pending** Instance methods take the object once as their first runtime input.
- **Pending** Module functions, static methods and constructors take no runtime receiver.
- **Pending** A constructor inherits its concrete target type's template bindings.
- **Pending** A constructor takes only the source and returns the target type.
- **Pending** Selecting a type template preserves the declaration until invocation.
- Program manages declaration creation and lookup.
- bok::Type extends arithmetic::Type with ownership, declaration kind and methods.
- Bok uses arithmetic::Instance for members, arguments and local variables.
- Argument names and default values do not distinguish overloads.
- Data member positions follow zero-based declaration order within the containing type.
- Positional member lookup counts direct data members only.
- Member type lookup returns the complete declared signature.
- An invalid type ID or member position yields an UNKNOWN signature.
- Program stores types in an append-only index_vector with program-wide integer IDs.
- An absent type uses -1 regardless of module qualification.
- Modules list type IDs in declaration order.
- **Pending** The owner chain identifies the enclosing module of a type.
- Program stores terms in an append-only index_vector with program-wide integer IDs.
- An absent term uses -1.
- Global term traversal follows registration order.
- Modules list term IDs in declaration order.
- **Pending** The owner chain identifies the enclosing module of a term.
- VariantId pairs a term ID with a variant index local to that term.
- Term implementation links select a specific variant of the referenced term.
- Module selections use explicit entry points separate from term IDs.
- **Pending** Register fully concrete declarations directly.
- **Pending** Keep declarations that depend on enclosing template parameters as templates until specialization.
- **Pending** Within each selected namespace, check the template registry before the concrete registry for type references and calls.
- **Pending** Apply template defaults before looking up a specialization, even when all template arguments are omitted.
- **Pending** A type reference or call matching both a defaulted template and an independent concrete declaration is a compiler error.
- **Pending** A template and its cached specialization count as one candidate.
- **Pending** Store template declarations and concrete specializations in separate registries.
- **Pending** Give each specialization a distinct ID, subject to the open numeric built-in question.
- **Pending** The chan interface is parameterized by the communicated data type.
- **Pending** Different protocols may implement chan and different encodings may implement fixed.
- **Pending** Stop expansion at the most abstract type supported by the dialect.
- **Pending** Expand array elements only when the dialect lacks array support.

## 9. Naming and storage

- Type, term and variant IDs remain stable for one compilation and may change on the next run.
- Callers must allow insertion to invalidate pointers and references to program objects.
- Mangled names must be stable across platforms and compiler versions.
- An argument hash alone currently cannot establish identity.
- **Pending** Ambiguous term resolution is a compiler error.
- **Pending** Unqualified lookup tries the current module first.
- **Pending** Only an absent local name allows global fallback.
- **Pending** Explicit qualification searches only the selected owner.
- **Pending** Callers can explicitly select the global module for built-ins.

## 10. Projects and persistence

- Technology selection currently applies to the whole program.
- Loading a project automatically discovers generated implementations.
- Generated artifacts are implementations that users may recover as source.
- **Pending** Discover declarations across modules before resolving references.
- **Pending** Construct implementations in dependency order after resolving references.
- **Pending** Changes to an ancestor invalidate cached descendants.
- **Pending** Preserve multiple implementations of the same term and dialect across runs.
- **Pending** Keep the incremental cache and derivation links in a local SQL database.
- **Pending** Reserve the build directory for deliverables once cache storage moves to SQL.
- **Pending** Different parts of one program may run on communicating backends.
- **Pending** Record external packages and dependencies in bok.mod.
- **Pending** Fetch dependencies from Git into the vendor directory during compilation.
- **Pending** Embedded !bok directives carry the information needed to relink imported artifacts.
