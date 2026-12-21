#include "instance.h"

#include <cstdio>

namespace bok {

void printInstance(const Instance &inst) {
	printf("instance %d %s {", inst.type.id, inst.name.c_str());
	for (int bound : inst.type.bounds) {
		printf("%d ", bound);
	}
	printf("}\n");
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
		printInstance(args[i]);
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
			const auto &a = d0.args[i].type;
			const auto &b = d1.args[i].type;
			// Missing type IDs can occur during lookup. Arithmetic compares resolved signatures only.
			if (a.empty() or b.empty()) {
				if (a.kind != b.kind or a.id != b.id or a.bounds != b.bounds) {
					return false;
				}
			} else if (a != b) {
				return false;
			}
		}
	} else if (d0.hashed and d1.hashed and d0.argsHash != d1.argsHash) {
		return false;
	}
	return true;
}

}
