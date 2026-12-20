#pragma once

#include "term.h"
#include "type.h"
#include "proto.h"

#include <common/index_vector.h>
#include <vector>
#include <string>

using std::vector;
using std::string;

namespace bok {

// Module represents a collection of terms (functions/processes) and types
// within the same namespace. It acts like a compilation unit.
struct Module {
	string name;  // Module name that serves as a namespace identifier
	vector<Term> terms;  // Collection of function/process definitions in this module
	vector<int> types;  // Program type IDs in declaration order
	vector<pair<string, string> > aliases;  // Type aliases for this module
	bool isTech;

	Module();
	~Module();
};

// Program is the top-level container for all modules in a program
struct Program {
	Program();
	~Program();

	index_vector<Type> types;  // Append through createType only
	vector<Module> mods;  // All modules in the program

	int global;  // Index of the global module containing built-in types

	int pushModule(string name);
	int findModule(string name) const;

	// Creates a new module with the given name
	// Returns the index of the newly created module
	int getModule(string name);

	// These operations use only the specified module, without global fallback.
	int createType(int mod, Type type);
	TermId createTerm(int mod, Term term);
	int findType(int mod, const string &name) const;
	vector<TermId> findTerms(int mod, const Decl &decl) const;
	TermId getTerm(int mod, Decl decl);

	// Finds a type across all modules by its qualified name
	// First searches in the global module, then in the module at 'index'
	// For qualified names (like "mod.type"), searches in the specified module
	int findType(string mod, string name, int index=-1) const;

	// Converts a typename into an instance
	Instance findInstance(Typename type, string name, int index=-1) const;

	// Converts a prototype into a declaration
	Decl findDecl(Prototype proto, int index=-1) const;

	// Find all terms that match this prototype
	vector<TermId> findTerms(std::string mod, Decl decl, int index=-1) const;
	vector<TermId> findTerms(Prototype proto, int index=-1) const;
	TermId getTerm(Prototype proto, int index=-1);

	Typename getTypename(int idx, std::vector<int> size=std::vector<int>()) const;
	Typename getTypename(const Instance &inst) const;
	Prototype getPrototype(const Decl &decl, std::string mod="") const;
	Prototype getPrototype(TermId idx) const;

	TermId begin() const;
	TermId next(TermId idx) const;
	TermId end() const;

	bool modValid(int mod) const;
	bool typeValid(int idx) const;
	bool modValid(TermId idx) const;
	bool termValid(TermId idx) const;
	bool varValid(VariantId idx) const;

	// Returns a const reference to the type at the specified type ID
	const Module &modAt(int mod) const;
	const Type &typeAt(int idx) const;
	
	// Returns a mutable reference to the type at the specified type ID
	Module &modAt(int mod);
	Type &typeAt(int idx);

	// Returns a const reference to the term at the specified TermId
	const Module &modAt(TermId idx) const;
	const Term &termAt(TermId idx) const;
	const Variant &varAt(VariantId idx) const;
	
	// Returns a mutable reference to the term at the specified TermId
	Module &modAt(TermId idx);
	Term &termAt(TermId idx);
	Variant &varAt(VariantId idx);

	size_t getArgsHash(Decl decl) const;

	// Prints the program contents for debugging
	void print(TermId id) const;
	void print(int id) const;
	void print(const Decl &decl) const;
	void print(const Instance &inst) const;
	void print(const Type &type) const;
	void print(const Term &term) const;
	void print(const Module &mod) const;
	void print() const;
};

// Initializes the global module with built-in types like chan, fixed, ufixed, bool
void loadGlobalTypes(Program &prgm);

}
