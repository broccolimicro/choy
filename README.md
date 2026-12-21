# Bok

Bok is the C++20 library that keeps track of a hardware design as it moves
between languages and stages of compilation. A process can start as a
handshaking expansion, acquire a production rule implementation and later
become a transistor circuit. Each representation is a **variant** of the
same **term**. A tool can follow those links back to the original process.

A [Program](docs/program.md) owns the design. A [Project](docs/project.md)
connects it to source files, generated artifacts and technology settings.
The host tool supplies the parsers, transformations and writers.

## Build and test

From this directory in a Bok checkout, use GNU Make and a C++20 compiler.

```sh
make -C ../common
make -C ../arithmetic
make -C ../parse
make -C ../boolean
make lib
```

This builds `libbok.a`. With GoogleTest built in `../../googletest/build`,
build the test executable and run it separately.

```sh
make tests
./test
```

See [Development](docs/development.md) for setup, filters and coverage.

## Quick start

Create a compound type and ask for its wire members. The program prints
`bus.request` and `bus.acknowledge` in declaration order.

```cpp
#include <bok/expand.h>
#include <iostream>

int main() {
    using arithmetic::Signature;
    bok::Program program;
    bok::loadGlobalTypes(program);
    int module = program.getModule("example");
    auto wire = program.findType("", "wire");
    Signature wireType(Signature::WIRE, wire);
    auto channel = bok::Type::typeOf("Handshake", {
        bok::Instance("request", wireType),
        bok::Instance("acknowledge", wireType)
    });
    int id = program.createType(module, channel);

    bok::VariableExpander members(program);
    members.registerType(wire);
    members.start(bok::Instance("bus", Signature(Signature::TYPE, id)));
    while (!members.done()) {
        std::cout << members.next().name << '\n';
    }
}
```

Save the example as `example.cpp` and run it from the library root.

```sh
c++ -std=c++20 -I. -I../arithmetic -I../common -I../parse -I../boolean example.cpp \
    libbok.a ../arithmetic/libarithmetic.a ../boolean/libboolean.a ../parse/libparse.a ../common/libcommon.a -o example
./example
```

## Documentation

Start with the [guide index](docs/README.md) or follow a complete
[build through the library](docs/architecture.md). The [compilation guide](docs/compilation.md)
explains how a host adds a new implementation to an existing term.

## License

Licensed by Broccoli, LLC under GNU GPL v3.

Written by Ned Bingham.
Copyright © 2025 Broccoli, LLC.

Bok is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Bok is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

A copy of the GNU General Public License may be found in COPYRIGHT.
Otherwise, see <https://www.gnu.org/licenses/>.

