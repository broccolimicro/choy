# From source files to circuit implementations

The [quick start](../README.md#quick-start) describes one handshake using two
wires. A compiler also needs to know which process uses those wires, where
its definition came from and how its implementations relate to each other.

[Design decisions and invariants](decisions.md) is the authority for accepted
rules. The guides describe current behavior. See [known discrepancies](../BUGS),
[planned work](../TODO) and [open questions](../proposals/questions.md).

1. [Architecture](architecture.md) follows a build from the command line to
   generated files and maps the responsibilities of the library and its host.
2. [Design concepts](concepts.md) distinguishes a declaration, a term, a
   variant and a file format.
3. [Program and names](program.md) explains how to resolve a name, identify
   an overload and retrieve an object.
4. [Variables](variables.md) follows the quick start through member expansion
   and explains how local names are scoped.
5. [Projects and files](project.md) covers registration, import paths,
   technology selection and generated artifacts.
6. [Compilation](compilation.md) traces an HSE graph into production rules
   and describes the current limits of pass planning.

[Development](development.md) maps tests to these behaviors and lists
what the local suite leaves unverified. These guides describe the current
implementation. Open design questions are identified alongside the code
that raises them.
