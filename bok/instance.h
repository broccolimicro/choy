#pragma once

#include <compare>
#include <vector>
#include <string>

using std::vector;
using std::string;

namespace bok {

// Instance represents a variable declaration
// This includes the type information and name, but not the value
struct Instance {
	Instance();
	Instance(int type, string name, vector<int> size=vector<int>());
	~Instance();
	
	int type = -1;    // Type of the instance
	string name;      // Name of the instance
	vector<int> size; // Array dimensions, if any

	// Prints the instance details for debugging
	void print() const;
};

// Equality comparison for instances - note that name is NOT considered
// for equality, only type and dimensions (semantic equality, not syntactic)
bool operator==(const Instance &i0, const Instance &i1);

struct TermId {
	TermId() = default;
	TermId(int mod, int index) : mod(mod), index(index) {}

	int mod = -1;
	int index = -1;

	bool hasTerm() const;
	auto operator<=>(const TermId &) const = default;
};

struct VariantId {
	TermId term;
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

