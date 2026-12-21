#pragma once

#include <arithmetic/type.h>
#include <compare>
#include <vector>
#include <string>

using std::vector;
using std::string;

namespace bok {

using arithmetic::Instance;

void printInstance(const Instance &inst);

struct VariantId {
	int term = -1;
	int var = -1;

	auto operator<=>(const VariantId &) const = default;
};

//     wires, data      devices, behaviors
// interface -> type, context -> func, struct

// Decl represents a function/method prototype
// Used for declaring functions, methods, and processes
struct Decl {
	Decl();
	Decl(string name, vector<Instance> args, int ret=-1, int recv=-1);
	~Decl();

	int recv = -1;         // Receiver type for methods (similar to 'this' in C++)
	string name;           // Name of the function/method/process
	vector<Instance> args; // Arguments to the function/method/process
	int ret = -1;          // Return type, or -1 if none

	bool qualified;
	bool hashed;
	size_t argsHash;

	// Prints the declaration details for debugging
	void print() const;
};

// checks recv, name, and args, ignores ret
bool operator==(const Decl &d0, const Decl &d1);

}

