# Design concepts

Imagine a processor with two adders. One sits on a path that limits
throughput. The other runs infrequently and has little room on the chip.
Both perform the same addition. Could the compiler use a faster circuit
for the first and a smaller circuit for the second? How would it know
that either circuit still implements the specified behavior?

Bok gives these questions separate names. A **term** identifies the
behavior. An **instance** says where it is used. A **variant** holds one
implementation. The **design space** contains the implementations still
available under the current constraints.

This guide follows that example through the library. The [decision log](decisions.md)
defines the rules. Sections marked **Planned** explain accepted designs
that the current code does not fully implement. [Open questions](../proposals/questions.md)
track choices that still need an answer.

## What belongs to a design?

A **project** connects source paths, formats, dependencies and technology
settings to a **program**. The program holds the definitions that tools
work on in memory. A **module** gives related types and terms a namespace.
Moving a source file can affect how the project finds it. Once a pass has
a term ID, it can work on the program without knowing the source path.

In the processor example, a module might declare a word type, an addition
function and a processor that uses it. Technology cells are also terms,
in the technology module. The same program can therefore describe a
component and the cells used to realize it.

See [Architecture](architecture.md) for the path through the host compiler.

## What stays the same when a circuit changes form?

A **declaration** describes how to refer to a term. It records a name,
an optional receiver for a method, arguments and return information.
A term can exist with only a declaration. This lets callers refer to
an external component before a body is available.

Whether a term is a function or a process depends on its implementation.
A function terminates and may return data. A process runs indefinitely
and returns nothing. A function with no return value illustrates why
the declaration alone cannot settle the distinction.

A **variant** holds one concrete definition. The logical declaration can
stay the same while the physical interface changes. For example, one
implementation could expose a data bus with handshake signals and another
could encode validity in the data wires themselves.

**Planned.** A complete term identity combines module, receiver, name,
template parameters and argument types. Return types do not distinguish
overloads. Multiple results form an anonymous tuple in declaration order.

## Names, IDs and persistent identity

A name passes through several forms during a build.

| Form | What it answers |
| --- | --- |
| `Typename` or `Prototype` | What did the source or user request? |
| `Instance` or `Decl` | Which types and dimensions does the declaration use? |
| Integer type or term ID | Where is the object in this program? |
| Mangled name | How can a later run identify an exported definition? |

Two overloads may share a name. Two variants may share a dialect.
Neither the name alone nor the dialect alone selects an implementation.

IDs last for one compilation. Inserting objects can invalidate C++
references, so a pass that creates terms should keep IDs and reacquire
references afterward. Mangled names must work across runs, platforms and
compiler versions. An argument hash alone cannot currently establish a
unique match.

**Planned.** Unqualified lookup should prefer the current module, with
explicit global access for built-ins. Ambiguous resolution should be an
error. The [current lookup paths](program.md) still prefer global names
and can select the first candidate. See [B02, B03 and B05](../BUGS).

## What belongs to a dialect?

A **dialect** identifies one internal representation, its computational
model and its level of abstraction. A dialect can serve several languages
or exist entirely inside the compiler. A **filetype** supplies a way to
read or write a representation. For example, the host associates both
Cog and ASTG files with the functional dialect.

CHP and HSE illustrate why the model matters. CHP describes data-level
behavior before state variable insertion. Passing a guard can correspond
to a transition realized by storage introduced later. HSE describes
wires after state variable insertion. A guard can enable an assignment
and become false again before it fires. Passing that guard alone does
not record a transition.

Each dialect uses one concrete C++ definition type. Bok stores the
payload in `std::any` so it can carry a graph, circuit or layout without
interpreting its internals. The host registers dialects and filetypes.
Code that retrieves a payload must know which type the dialect uses.

## What does a consumer understand?

A **data type** describes stored data. An **interface** describes
supported behavior. An [Instance](../bok/instance.h) gives a use of a type
a name and dimensions. The same structure describes a member, an argument
or a local variable. A term's symbol table records lexical scopes, so an
inner declaration can shadow an outer name without changing the outer
object.

Each dialect owns its type and symbol semantics. CHP, GC and Flow share
arithmetic for data-level typing. A dialect such as Verilog can use its
own rules. Translating a variable therefore requires knowing which parts
of its structure the receiving dialect understands.

In the [quick start](../README.md#quick-start), a handshake contains
`request` and `acknowledge`. A wire-level consumer asks for those two
members. A consumer that understands a complete handshake can work with
the whole bus.

**Planned.** Expansion stops at the most abstract supported type. If both
the handshake and its wires are recognized, the consumer should receive
the handshake once. The [current expander](variables.md) can also emit
its children ([B01](../BUGS)). Array elements should be expanded only
for consumers that cannot handle arrays.

### Templates, protocols and arithmetic

**Planned.** A template describes a family. A specialization supplies
concrete parameters and receives its own registry entry. For example,
`chan<T>` describes communication of values of type `T`. Different
protocols can implement that interface, just as different numeric
encodings can implement `fixed`. A connection between incompatible
encodings needs a converter. A cast between custom encodings should
invoke the corresponding conversion term.

Program already assigns the integer IDs arithmetic expects. The planned
[Resolver](../proposals/registry.md) will implement arithmetic's `TypeSet`
with the referring module as its lookup context. If addition needs a
wider result, arithmetic can ask
the registry for the corresponding specialization. How numeric built-ins
share IDs and where the registry stores encoding fields remain open.

## Three relationships in the processor

| Relationship | Example | What it records |
| --- | --- | --- |
| Instantiation | The processor uses the adder twice. | Where behavior is needed |
| Derivation | Production rules came from an HSE graph. | How an implementation was obtained |
| Refinement | One term implements another with a matching declaration. | Which substitution must be justified |

### Instantiation

A hardware instance references a term. The two adder instances can select
different implementations. This use of “instance” describes a relationship
inside a dialect. Bok's `Instance` structure describes a typed declaration.

Hardware instantiation must be acyclic. A process can run forever without
instantiating another copy of itself. Decomposition can introduce new
terms, and later passes can combine or flatten instances. The synthesis
routines that perform these changes own the correspondence through their
linkers. Bok plans to store explicit term dependencies so it can schedule
work without interpreting each dialect's internal hierarchy.

### Derivation

An implemented term has one root variant. Each derived variant records
one parent, and a parent may have several children. For example, two
state assignments can lead to different implementations of one adder.

```text
Adder
└── Original HSE graph
    ├── State assignment A
    │   └── Production rules A
    └── State assignment B
        └── Production rules B
```

Once a variant has children, further analysis is allowed but changing
its behavior would undermine the history those children record.
[Term::createVariant](../bok/term.cpp) records the links. The links alone
cannot show that a transformation was correct.

### Refinement and the environment

[Term::impl](../bok/term.h) relates distinct terms with matching
declarations. Refinement is directional. If A implements B, the converse
does not follow. The environment matters too. A circuit that assumes a
particular timing relationship needs a surrounding circuit that meets it.

**Planned.** Cosimulation should establish that lowering preserves the
original behavior throughout the state space. The comparison must account
for the relationship between environments. For example, a slack-elastic
system may tolerate a change in buffering. Exactly which observations
must agree, and how to validate stronger assumptions, remain open.

## Which choices does a pass leave available?

**Planned.** The design space starts with every implementation satisfying
the specification and current constraints. Choosing a timing model,
encoding, logic family or backend can eliminate alternatives. Independent
regions of a term may admit different choices.

| Pass | Effect | Example |
| --- | --- | --- |
| Analysis | Learns something about the representation | Compute reachable states |
| Rotation | Stays in one dialect and preserves every implementation choice | Normalize a graph when all choices survive |
| Reduction | Narrows choices or changes dialect | Select a state assignment or translate HSE to production rules |

Classification and storage answer different questions. Every dialect
change counts as a reduction, even a mandatory translation that preserves
all choices. A reduction creates a new variant only when it narrows the
choices. How to store a choice-preserving translation of a variant that
already has children is still open.

### How a pass becomes ready

A pass operates on one term. Its **guard** describes what the selected
variant must satisfy. Its **dependency predicate** applies to every
instantiated term. Its **action** describes the facts guaranteed afterward,
including facts that cease to hold.

For example, a processor pass might require an implementation for each
adder before it can proceed. Finding one suitable adder would leave the
other dependency unresolved. The planner needs to reason forward from
available implementations and backward from the requested result.

A pass can fail after making changes, so execution needs a checkpoint.
Copying a payload can leave pointers to shared mutable objects. A useful
rollback test would modify such an object and verify that the original
contents are restored. The checkpoint interface remains open.

The [compilation guide](compilation.md) distinguishes the host's working
builder from the library's unfinished planner.

## What does the compiler know about a variant?

Metadata records a dialect, named properties and a cost. An absent property
is false. In the host's HSE passes, `proto.states` marks completed state
analysis and `proto.conflicts` can hold an encoder. A graph edit can make
that encoder stale. The pass decides which information a child inherits
and which results it invalidates.

**Planned.** Separate guarantees about the circuit, computed analysis
results and the history of work performed. Knowing a conflict check ran
is different from knowing the circuit is conflict-free.

### Choosing between the adders

The current metadata holds a scalar cost. The planned objective model
uses a vector of real-valued metrics. A faster adder may consume more
area or energy. A vector keeps that tradeoff visible until the compiler
knows which objective matters for each use. Early estimates can guide
search, but their accuracy is uncertain.

The initial search plan uses branch and bound with heuristic ordering.
How to rank same-dialect variants, break ties and retain competing
tradeoffs remains open. Compilation is complete when the full system
can be mapped to the requested backend infrastructure. Technology
selection currently applies program-wide. The longer-term goal allows
communicating regions on different backends.

## What survives the next build?

A [Project](project.md) locates sources, asks registered loaders to
populate the program and discovers generated artifacts in `build/`.
A writer can emit a file per term, module or project. An exported circuit
can itself become a source implementation when a suitable loader exists.
Finding the file establishes its presence, not its freshness.

**Planned.** Discover declarations across modules, resolve references,
then construct implementations in dependency order. This lets the
processor refer to an adder declared later while still building the
adder first. External packages will be described in `bok.mod` and fetched
from Git into the vendor directory during compilation.

A local SQL cache will keep alternative implementations and derivation
links across runs. Changing an ancestor invalidates cached descendants.
The build directory will hold deliverables, with embedded `!bok` information
for relinking imported artifacts. How changes to technology settings or
referenced terms affect cache validity remains open.
