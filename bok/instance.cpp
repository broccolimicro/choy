#include "instance.h"

#include <common/message.h>

namespace bok {

Instance::Instance() {
}

Instance::Instance(int type, string name, vector<int> size) {
	this->type = type;
	this->name = name;
	this->size = size;
}

Instance::~Instance() {
}

void Instance::print() const {
	printf("instance %d %s {", type, name.c_str());
	for (int i = 0; i < (int)size.size(); i++) {
		printf("%d ", size[i]);
	}
	printf("}\n");
}

bool operator==(const Instance &i0, const Instance &i1) {
	// Note: We don't compare names - two instances with different names
	// but the same type and dimensions are considered equal. This is 
	// semantic equality rather than syntactic equality.
	if (i0.type != i1.type or i0.size.size() != i1.size.size()) {
		return false;
	}
	
	for (int i = 0; i < (int)i0.size.size(); i++) {
		if (i0.size[i] != i1.size[i]) {
			return false;
		}
	}
	
	return true;
}

TermId::TermId(int mod, int index, int var) {
	this->mod = mod;
	this->index = index;
	this->var = var;
}

TermId::~TermId() {
}

bool TermId::hasMod() const {
	return mod >= 0;
}

bool TermId::hasTerm() const {
	return mod >= 0 and index >= 0;
}

bool TermId::hasVar() const {
	return mod >= 0 and index >= 0 and var >= 0;
}

bool operator==(TermId t0, TermId t1) {
	return t0.mod == t1.mod and t0.index == t1.index and t0.var == t1.var;
}

bool operator!=(TermId t0, TermId t1) {
	return t0.mod != t1.mod or t0.index != t1.index or t0.var != t1.var;
}

bool operator<(TermId t0, TermId t1) {
	return t0.mod < t1.mod or (t0.mod == t1.mod and (t0.index < t1.index or (t0.index == t1.index and t0.var < t1.var)));
}

bool operator>(TermId t0, TermId t1) {
	return t0.mod > t1.mod or (t0.mod == t1.mod and (t0.index > t1.index or (t0.index == t1.index and t0.var > t1.var)));
}

bool operator<=(TermId t0, TermId t1) {
	return t0.mod < t1.mod or (t0.mod == t1.mod and (t0.index < t1.index or (t0.index == t1.index and t0.var <= t1.var)));
}

bool operator>=(TermId t0, TermId t1) {
	return t0.mod > t1.mod or (t0.mod == t1.mod and (t0.index > t1.index or (t0.index == t1.index and t0.var >= t1.var)));
}

Decl::Decl() {
	this->qualified = true;
	this->hashed = false;
	this->argsHash = 0;
}

Decl::Decl(string name, vector<Instance> args, int ret, int recv) {
	this->name = name;
	this->args = args;
	this->ret = ret;
	this->recv = recv;
	this->qualified = true;
	this->hashed = false;
	this->argsHash = 0;
}

Decl::~Decl() {
}

void Decl::print() const {
	printf("decl %d %s {\n", recv, name.c_str());
	for (int i = 0; i < (int)args.size(); i++) {
		args[i].print();
	}
	printf("} %d hash=%zu\n", ret, argsHash);
}

bool operator==(const Decl &d0, const Decl &d1) {
	if (d0.recv != d1.recv or d0.name != d1.name) {
		return false;
	}

	if (d0.qualified and d1.qualified) {
		if (d0.args.size() != d1.args.size()) {
			return false;
		}

		for (int i = 0; i < (int)d0.args.size(); i++) {
			if (not (d0.args[i] == d1.args[i])) {
				return false;
			}
		}
	} else if (d0.hashed and d1.hashed and d0.argsHash != d1.argsHash) {
		return false;
	}
	return true;
}

}
