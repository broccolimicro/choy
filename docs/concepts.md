# Design concepts

## What stays the same when a circuit changes form?

A declaration describes how a caller refers to a function, method or
process. A term owns that declaration, local symbols and implementations.
A variant holds one implementation. Converting an HSE graph into production
rules adds a variant while keeping the module and term indices.

Two overloads can share a name and still be separate terms. Conversely,
two variants of one term can share a dialect. The dialect alone cannot
identify a particular implementation.

[Term::impl](../bok/term.h) records a different relationship between
distinct terms. The source comments describe equivalent behavior within
a set of valid environments. How to specify those environments and check
equivalence remains open. A recorded derivation by itself proves no such
equivalence.

## What does a consumer understand?

A type describes members and methods. An instance puts a name and
dimensions on a use of a type. A consumer that understands a handshake
can request the whole bus in the [example](../README.md#quick-start).
A consumer that understands wires can request the two members instead.
Both consumers read the same type definition.

## What belongs to a language?

A dialect identifies what a definition means to the host. A filetype
identifies how to read or write it. For instance, the host associates
both Cog and ASTG files with the functional dialect. Sharing a dialect
does not imply that every filetype supports both reading and writing.

The library keeps the concrete definition in `std::any`. The host knows
which C++ object belongs to each dialect. This lets the shared program
model carry language-specific graphs and layouts without depending on
each of their libraries. It also places responsibility for agreeing on
payload types and property names on the host.
