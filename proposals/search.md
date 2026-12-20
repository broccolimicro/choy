# Design-space exploration

[Decisions 4–6](../docs/decisions.md) · [Questions 4–6](questions.md) · T06, T07, T11

## Explore decisions without committing the whole system

Start with all implementations admitted by the specification and target.
A choice in one region can change the legal encodings or timing models
of its neighbors. The [hierarchy proposal](hierarchy.md) gives an example
where a locally attractive placement needs an expensive converter.

The working hypothesis is to let [dependency planning](passes.md) find
the analyses and rotations needed for a candidate reduction. Search then
compares the consequences of alternative decisions. A mandatory dialect
change can move the search forward without introducing a choice. Search
nodes may describe choices across many terms even though each pass targets
one term.

## Establish a small reference problem

Give each of two adder instances a compact and a fast implementation.
Enumerate the four assignments, including the two mixed assignments.
Check timing and area limits, then account for any required links. Record
which complete systems are legal and their measured costs. Repeat with a
target for which no assignment works.

Keep real-valued metrics separate. Energy, throughput, area, latency,
slack, robustness and modularity may matter in different combinations.
Define units, measurement scope and whether larger values are desirable
before comparing candidates. Throughput of a pipeline, for example, cannot
generally be obtained by adding the throughput of its stages.

One option is to retain the Pareto frontier. A candidate dominates another
when it is at least as good in every objective and better in one. Compare
complete candidates under the same constraints. Whether to retain the
whole frontier or select according to the caller's priorities remains open.

## Initial algorithm

Use constrained branch and bound with heuristic ordering.

1. Start from the target constraints and identify enabled decisions.
2. Order alternatives using inexpensive estimates of downstream effects.
3. Checkpoint, try a choice and propagate any new constraints. Restore
   the checkpoint before exploring a sibling.
4. Discard a branch if it is demonstrably infeasible. For a minimization
   objective, a proven lower bound can also show that no completion can
   improve the best known result. Without a safe bound, keep exploring.
5. Evaluate complete mappings, including communication costs. Retain
   results under the selected objective policy.

A prediction can be wrong. Use it to order work. Pruning by an unverified
estimate can discard the only legal completion. Compare against exhaustive
enumeration with deliberately misleading estimates. Measure explored nodes,
time to first legal mapping, final quality and total planning cost.
Distinguish an exhausted budget from proof that no mapping exists.

## Learned search guidance

The AlphaGo analogy suggests two experiments. A policy model could rank
legal reductions given the partial implementation and target. A value
model could estimate the downstream metrics of a partial design. A tree
search could use both to balance familiar choices against less explored
ones. These are research options. No particular model, training method
or tree search algorithm has been selected.

Collect reproducible decision traces with legal alternatives, context,
target, measured outcomes and failure reasons. Separate estimates from
measurements. Evaluate on unseen designs and technologies under the same
budget as the heuristic baseline. Keep legality, refinement checks and
safe bounds independent of predictions. Fall back to heuristic ordering
when a model is unavailable or performs poorly.
