#include "program.h"

#include <algorithm>

namespace bok {

Module::Module() {
	isTech = false;
}

Module::~Module() {
}

Program::Program() {
	global = -1;
}

Program::~Program() {
}

int Program::pushModule(string name) {
	mods.push_back(Module());
	mods.back().name = name;
	return (int)mods.size()-1;
}

int Program::findModule(string name) const {
	for (int i = 0; i < (int)mods.size(); i++) {
		if (mods[i].name == name) {
			return i;
		}
	}
	return -1;
}

int Program::getModule(string name) {
	int result = findModule(name);
	if (result < 0) {
		result = pushModule(name);
	}

	return result;
}

int Program::createType(int mod, Type type) {
	type.mod = mod;
	int id = (int)types.emplace(type);
	mods[mod].types.push_back(id);
	return id;
}

int Program::findType(int mod, const string &name) const {
	for (int id : mods[mod].types) {
		if (types[id].name == name) {
			return id;
		}
	}
	return -1;
}

vector<int> Program::findTerms(int mod, const Decl &decl) const {
	vector<int> result;
	for (int id : mods[mod].terms) {
		if (terms[id].decl == decl) {
			result.push_back(id);
		}
	}
	return result;
}

int Program::findType(string mod, string name, int index) const {
	if (name.empty()) {
		return -1;
	}

	if (mod.empty()) {
		// For unqualified names, we have a type lookup priority:
		// 1. First check the global module (for built-in types)
		// 2. Then check the current module (specified by 'index')
		int result = -1;
		if (global >= 0) {
			result = findType(global, name);
		}

		if (result < 0 and index >= 0) {
			result = findType(index, name);
		}

		return result;
	}

	// For qualified names, extract the module and look for the type in that
	// module
	index = findModule(mod);
	if (index >= 0) {
		return findType(index, name);
	}
	return -1;
}

Instance Program::findInstance(Typename type, string name, int index) const {
	return Instance(findType(type.mod, type.name, index), name, type.size);
}

Decl Program::findDecl(Prototype proto, int index) const {
	if (proto.qualified and not proto.hashed) {
		proto.hashArgs();
	}

	Decl result;
	if (not proto.mod.empty()) {
		index = findModule(proto.mod);
	}

	result.name = proto.name;
	if (not proto.recv.empty()) {
		result.recv = findType(proto.mod, proto.recv, index);
	}
	result.argsHash = proto.argsHash;
	result.qualified = proto.qualified;
	result.hashed = proto.hashed;
	for (const auto &arg : proto.args) {
		result.args.push_back(findInstance(arg, "", index));
	}
	return result;
}

vector<int> Program::findTerms(std::string mod, Decl decl, int index) const {
	if (decl.qualified and not decl.hashed) {
		decl.argsHash = getArgsHash(decl);
		decl.hashed = true;
	}

	vector<int> result;
	if (mod.empty()) {
		// Then this is in the global namespace
		if (global >= 0) {
			result = findTerms(global, decl);
		}

		if (result.empty() and index >= 0) {
			result = findTerms(index, decl);
		}
		return result;
	}

	index = findModule(mod);
	if (index >= 0) {
		result = findTerms(index, decl);
	}
	return result;
}

vector<int> Program::findTerms(Prototype proto, int index) const {
	vector<int> result;
	if (proto.empty()) {
		return result;
	}

	return findTerms(proto.mod, findDecl(proto), index);
}

int Program::getTerm(Prototype proto, int index) {
	if (not proto.mod.empty()) {
		index = getModule(proto.mod);
	}

	return getTerm(index, findDecl(proto, index));
}

Typename Program::getTypename(int idx, std::vector<int> size) const {
	Typename result;
	if (typeValid(idx)) {
		result.mod = mods[typeAt(idx).mod].name;
		result.name = typeAt(idx).name;
	}
	result.size = size;
	return result;
}

Typename Program::getTypename(const Instance &inst) const {
	return getTypename(inst.type, inst.size);
}

Prototype Program::getPrototype(const Decl &decl, std::string mod) const {
	Prototype result;
	result.mod = mod;
	result.name = decl.name;
	if (typeValid(decl.recv)) {
		result.recv = typeAt(decl.recv).name;
	}
	for (auto i = decl.args.begin(); i != decl.args.end(); i++) {
		result.args.push_back(getTypename(*i));
	}
	result.argsHash = getHash(result.args);
	result.qualified = true;
	result.hashed = true;
	return result; 
}

Prototype Program::getPrototype(int idx) const {
	if (not termValid(idx)) {
		return Prototype();
	}
	const auto &term = termAt(idx);
	return getPrototype(term.decl, modAt(term.mod).name);
}

int Program::begin() const {
	for (const auto &mod : mods) {
		if (not mod.terms.empty()) {
			return mod.terms.front();
		}
	}
	return end();
}

int Program::next(int idx) const {
	if (not termValid(idx)) {
		return end();
	}
	int mod = termAt(idx).mod;
	// Append-only registration keeps each module's IDs in increasing order.
	const auto &ids = mods[mod].terms;
	auto next = std::upper_bound(ids.begin(), ids.end(), idx);
	if (next != ids.end()) {
		return *next;
	}
	for (++mod; mod < (int)mods.size(); mod++) {
		if (not mods[mod].terms.empty()) {
			return mods[mod].terms.front();
		}
	}
	return end();
}

int Program::end() const {
	return -1;
}

bool Program::modValid(int mod) const {
	return mod >= 0 and mod < (int)mods.size();
}

bool Program::typeValid(int idx) const {
	return types.is_valid(idx);
}

bool Program::termValid(int idx) const {
	return terms.is_valid(idx);
}

bool Program::varValid(VariantId idx) const {
	return termValid(idx.term) and idx.var >= 0 and idx.var < (int)termAt(idx.term).variants.size();
}

const Module &Program::modAt(int mod) const {
	return mods[mod];
}

const Type &Program::typeAt(int idx) const {
	return types[idx];
}

Module &Program::modAt(int mod) {
	return mods[mod];
}

Type &Program::typeAt(int idx) {
	return types[idx];
}

const Term &Program::termAt(int idx) const {
	return terms[idx];
}

const Variant &Program::varAt(VariantId idx) const {
	return termAt(idx.term).variants[idx.var];
}

Term &Program::termAt(int idx) {
	return terms[idx];
}

Variant &Program::varAt(VariantId idx) {
	return termAt(idx.term).variants[idx.var];
}

size_t Program::getArgsHash(Decl decl) const {
	std::vector<Typename> args;
	for (auto i = decl.args.begin(); i != decl.args.end(); i++) {
		args.push_back(getTypename(*i));
	}
	return getHash(args);
}

int Program::getTerm(int mod, Decl decl) {
	if (decl.qualified and decl.argsHash == 0) {
		decl.argsHash = getArgsHash(decl);
		decl.hashed = true;
	}
	auto ids = findTerms(mod, decl);
	if (ids.empty()) {
		return createTerm(mod, decl);
	}
	if (ids.size() > 1u) {
		warning("", "ambiguous term names", __FILE__, __LINE__);
	}

	auto &existing = termAt(ids.front()).decl;
	if (not existing.qualified and decl.qualified) {
		existing = decl;
	}
	return ids.front();
}

int Program::createTerm(int mod, Term term) {
	if (term.decl.qualified and term.decl.argsHash == 0) {
		term.decl.argsHash = getArgsHash(term.decl);
		term.decl.hashed = true;
	}
	term.mod = mod;
	int id = (int)terms.emplace(term);
	mods[mod].terms.push_back(id);
	return id;
}

void Program::printTerm(int id) const {
	std::string result = "undef";
	if (termValid(id)) {
		result = getPrototype(id).to_string();
	}
	printf("%s", result.c_str());
}

void Program::printType(int id) const {
	std::string result = "void";
	if (typeValid(id)) {
		result = typeAt(id).name;
	}
	printf("%s", result.c_str());
}

void Program::print(const Decl &decl) const {
	if (typeValid(decl.recv)) {
		printType(decl.recv);
		printf("::");
	}
	printf("%s(", decl.name.c_str());
	for (int i = 0; i < (int)decl.args.size(); i++) {
		if (i != 0) {
			printf(", ");
		}
		print(decl.args[i]);
	}
	printf(") ");
	printType(decl.ret);
	printf(" hash=%zu", decl.argsHash);
}

void Program::print(const Instance &inst) const {
	printType(inst.type);
	printf(" %s", inst.name.c_str());
	for (int i = 0; i < (int)inst.size.size(); i++) {
		printf("[%d]", inst.size[i]);
	}
}

void Program::print(const Type &type) const {
	std::string typestr = "invalid";
	if (type.kind == -1) {
		typestr = "interface";
	} else if (type.kind >= 0) {
		typestr = "type";
	}

	// Print type details for debugging
	printf("%s %s {\n", typestr.c_str(), type.name.c_str());
	// Print all data members
	for (int i = 0; i < (int)type.members.size(); i++) {
		printf("instance ");
		print(type.members[i]);
		printf("\n");
	}
	// Print all methods
	for (int i = 0; i < (int)type.methods.size(); i++) {
		printf("decl ");
		print(type.methods[i]);
		printf("\n");
	}
	printf("}\n");
}

void Program::print(const Term &term) const {
	// Print term details for debugging
	printf("term ");
	print(term.decl);
	printf("\n");
	for (int i = 0; i < (int)term.variants.size(); i++) {
		printf("\t%d: ", i);
		term.variants[i].meta.print();
		printf(" -> {");
		for (int j = 0; j < (int)term.variants[i].derived.size(); j++) {
			if (j != 0) {
				printf(" ");
			}
			printf("%d", term.variants[i].derived[j]);
		}
		printf("}\n");
	}
}

void Program::print(const Module &mod) const {
	printf("module %s {\n", mod.name.c_str());
	for (int i = 0; i < (int)mod.types.size(); i++) {
		print(typeAt(mod.types[i]));
	}
	for (int i = 0; i < (int)mod.terms.size(); i++) {
		print(termAt(mod.terms[i]));
	}
	printf("}\n");
}

void Program::print() const {
	for (int i = 0; i < (int)mods.size(); i++) {
		print(mods[i]);
	}
}

void loadGlobalTypes(Program &prgm) {
	if (prgm.global >= 0) {
		return;
	}
	prgm.global = prgm.pushModule("");
	for (const char *name : {"wire", "bool", "ufixed", "fixed", "chan"}) {
		prgm.createType(prgm.global, Type::interfaceOf(name));
	}
}

}
