# Refinement and cosimulation

[Decisions 1–3](../docs/decisions.md) · [Questions 2](questions.md) · T05

## What must a lowering preserve?

A parent link records how a variant was produced. The verification goal
is to establish that the lowered behavior implements the original over
the full state space. A separate obligation arises when one term explicitly
implements another term with a matching declaration. That obligation is
directional. The reverse substitution requires its own justification.

Consider an implementation that adds a buffer. A slack-elastic environment
might tolerate the change in outstanding transactions. Another environment
could depend on the original backpressure. A successful payload comparison
alone cannot tell those cases apart.

## First experiment

Choose a small finite handshake with a known reset state. Begin with
identical environments and a simple one-to-one mapping of visible events.
Then introduce a second physical encoding of the same logical channel.

1. Have each dialect describe how its physical activity corresponds to
   logical inputs and outputs. Keep the mapping with the synthesis linker.
2. Explore reachable pairs of states under legal environment actions.
   Account for internal transitions between visible events. Retain the
   predecessor and event that reached each pair.
3. Check the candidate against allowed specification behavior. For a
   nondeterministic specification, preserve the set of possible matches
   until an observation rules them out. A single arbitrary run can reject
   a valid implementation or overlook an invalid branch.
4. Report an unmatched event with its trace, variant IDs and assumptions.
   Distinguish incomplete exploration from successful exhaustive checking.

Try an unchanged implementation, a recoded handshake, a dropped request,
an extra acknowledgement and an implementation that stalls. A trace
check alone may miss a stall. Decide how to represent progress, fairness,
deadlock and unobservable cycles before claiming full refinement.

## Environment boundary

Specify the direction of environment refinement and who discharges new
timing assumptions. Test a buffered implementation in both a slack-elastic
context and a context with bounded capacity. Identify which ordering,
concurrency and synchronization observations must agree in each case.

Keep an unverified candidate separate from verified results. If a mapping
or environment relation is unavailable, retain the parent and explain the
missing obligation. Do not assume that a chain of local checks composes
until their assumptions have also been checked.
