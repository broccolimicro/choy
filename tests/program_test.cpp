#include <gtest/gtest.h>
#include <bok/program.h>

using namespace bok;
using arithmetic::Signature;

// Setup helper function to create a test program with modules and types
Program createTestProgram() {
	Program prog;

	// Create modules
	int mod1 = prog.getModule("Mod1");
	int mod2 = prog.getModule("Mod2");

	// Add types to Mod1
	Type type1 = Type::typeOf("Type1");
	Type type2 = Type::typeOf("Type2");
	prog.createType(mod1, type1);
	prog.createType(mod1, type2);

	// Add types to Mod2
	Type type3 = Type::typeOf("Type3");
	prog.createType(mod2, type3);

	// Load global types
	loadGlobalTypes(prog);

	return prog;
}

// Test type creation in modules
TEST(ProgramTest, TypeCreation) {
	Program prog;

	// Create a module
	int modIdx = prog.getModule("TestModule");

	// Create types
	Type regularType = Type::typeOf("RegularType");
	Type interfaceType = Type::interfaceOf("InterfaceType");

	// Add types to the module
	int typeIdx1 = prog.createType(modIdx, regularType);
	int typeIdx2 = prog.createType(modIdx, interfaceType);

	// Verify types were added correctly
	EXPECT_EQ(typeIdx1, 0);
	EXPECT_EQ(typeIdx2, 1);
	EXPECT_EQ(prog.mods[modIdx].types.size(), 2u);
	EXPECT_EQ(prog.types[typeIdx1].name, "RegularType");
	EXPECT_EQ(prog.types[typeIdx2].name, "InterfaceType");
	EXPECT_EQ(prog.types[typeIdx1].kind, Type::TYPE);
	EXPECT_EQ(prog.types[typeIdx2].kind, Type::INTERFACE);
}

TEST(ProgramTest, RegisteredTypesShareArithmeticDeclarations) {
	Program prog;
	int mod = prog.getModule("A");
	int port = prog.createType(mod, Type::interfaceOf("Port", {Decl("read", {})}));
	Signature source(Signature::TYPE, port);
	Type packet = Type::typeOf("Packet", {{"data", source}});
	EXPECT_TRUE(packet.params.empty());
	packet.params.emplace_back("T", source);
	int id = prog.createType(mod, packet);

	const arithmetic::Type &decl = prog.types[id];
	EXPECT_EQ(decl.name, "Packet");
	ASSERT_EQ(decl.params.size(), 1u);
	EXPECT_EQ(decl.params[0].name, "T");
	EXPECT_EQ(decl.params[0].type, source);
	ASSERT_EQ(decl.members.size(), 1u);
	EXPECT_EQ(decl.members[0].name, "data");
	EXPECT_EQ(decl.members[0].type, source);
	EXPECT_EQ(prog.types[id].mod, mod);
	EXPECT_EQ(prog.types[id].kind, Type::TYPE);

	const arithmetic::Type &iface = prog.types[port];
	EXPECT_EQ(iface.name, "Port");
	EXPECT_TRUE(iface.params.empty());
	EXPECT_TRUE(iface.members.empty());
	EXPECT_EQ(prog.types[port].kind, Type::INTERFACE);
	ASSERT_EQ(prog.types[port].methods.size(), 1u);
	EXPECT_EQ(prog.types[port].methods[0].name, "read");
}

TEST(ProgramTest, MemberPositionsFollowTheContainingType) {
	Program prog;
	int a = prog.getModule("A");
	int b = prog.getModule("B");
	int value = prog.createType(a, Type::typeOf("Value"));
	int first = prog.createType(a, Type::typeOf("Packet", {{"data", Signature(Signature::TYPE, value, {8})}}));
	int second = prog.createType(b, Type::typeOf("Packet", {
		{"tag", Signature(Signature::TYPE, value)},
		{"size", Signature(Signature::TYPE, value)},
		{"data", Signature(Signature::TYPE, value, {8})}
	}));

	EXPECT_EQ(prog.memberCount(value), 0);
	EXPECT_EQ(prog.resolveMember(value, "data"), -1);
	EXPECT_EQ(prog.memberCount(first), 1);
	EXPECT_EQ(prog.resolveMember(first, "data"), 0);
	EXPECT_EQ(prog.resolveMember(first, "tag"), -1);
	EXPECT_EQ(prog.memberCount(second), 3);
	EXPECT_EQ(prog.resolveMember(second, "tag"), 0);
	EXPECT_EQ(prog.resolveMember(second, "size"), 1);
	EXPECT_EQ(prog.resolveMember(second, "data"), 2);

	for (int i = 0; i < 256; i++) {
		prog.createType(b, Type::typeOf("Extra" + std::to_string(i)));
	}
	EXPECT_EQ(prog.resolveMember(first, "data"), 0);
	EXPECT_EQ(prog.resolveMember(second, "data"), 2);
}

TEST(ProgramTest, MemberTypePreservesDeclaredSignature) {
	Program prog;
	int mod = prog.getModule("A");
	int tag = prog.createType(mod, Type::typeOf("Tag"));
	int fixed = prog.createType(mod, Type::typeOf("Fixed"));
	Signature data(Signature::REAL, fixed, {2, 3});
	data.width = 12;
	data.offset = -4;
	data.radix = 10;
	data.isSigned = true;
	int packet = prog.createType(mod, Type::typeOf("Packet", {
		{"tag", Signature(Signature::TYPE, tag)},
		{"data", data}
	}));
	int member = prog.resolveMember(packet, "data");
	for (int i = 0; i < 256; i++) {
		prog.createType(mod, Type::typeOf("Extra" + std::to_string(i)));
	}

	EXPECT_EQ(prog.memberType(packet, 0), Signature(Signature::TYPE, tag));
	Signature result = prog.memberType(packet, member);
	EXPECT_EQ(result.kind, Signature::REAL);
	EXPECT_EQ(result.id, fixed);
	EXPECT_EQ(result.bounds, (std::vector<int>{2, 3}));
	EXPECT_EQ(result.width, 12);
	EXPECT_EQ(result.offset, -4);
	EXPECT_EQ(result.radix, 10);
	EXPECT_TRUE(result.isSigned);
	EXPECT_EQ(prog.memberType(packet, -1).kind, Signature::UNKNOWN);
	EXPECT_EQ(prog.memberType(packet, 2).kind, Signature::UNKNOWN);
}

TEST(ProgramTest, MemberLookupExcludesMethodsAndMissingTypes) {
	Program prog;
	int mod = prog.getModule("A");
	int iface = prog.createType(mod, Type::interfaceOf("Port", {Decl("read", {})}));
	for (int type : {iface, -1, iface + 1}) {
		EXPECT_EQ(prog.memberCount(type), 0);
		EXPECT_EQ(prog.resolveMember(type, "read"), -1);
		EXPECT_EQ(prog.memberType(type, 0).kind, Signature::UNKNOWN);
	}
}

// Test global types
TEST(ProgramTest, GlobalTypes) {
	Program prog;

	// Initially there should be no global module
	EXPECT_EQ(prog.global, -1);

	// Load global types
	loadGlobalTypes(prog);

	// Now there should be a global module
	EXPECT_GE(prog.global, 0);

	// Check the global module has the expected types
	Module &globalMod = prog.mods[prog.global];
	EXPECT_GT(globalMod.types.size(), 0u);

	// Find the expected built-in types
	bool foundChan = false;
	bool foundFixed = false;
	bool foundUfixed = false;
	bool foundBool = false;

	for (int id : globalMod.types) {
		const Type &type = prog.types[id];
		if (type.name == "chan") foundChan = true;
		if (type.name == "fixed") foundFixed = true;
		if (type.name == "ufixed") foundUfixed = true;
		if (type.name == "bool") foundBool = true;
	}

	EXPECT_TRUE(foundChan);
	EXPECT_TRUE(foundFixed);
	EXPECT_TRUE(foundUfixed);
	EXPECT_TRUE(foundBool);
}

// Test type lookup with unqualified names
TEST(ProgramTest, UnqualifiedTypeLookup) {
	Program prog = createTestProgram();

	// Look up types in Mod1
	int type1Id = prog.findType("", "Type1", 0);
	int type2Id = prog.findType("", "Type2", 0);

	ASSERT_TRUE(prog.typeValid(type1Id));
	ASSERT_TRUE(prog.typeValid(type2Id));
	EXPECT_EQ(prog.types[type1Id].mod, 0);
	EXPECT_EQ(type1Id, 0);
	EXPECT_EQ(prog.types[type2Id].mod, 0);
	EXPECT_EQ(type2Id, 1);

	// Look up a type that doesn't exist in Mod1
	int nonExistentId = prog.findType("", "NonExistent", 0);
	EXPECT_EQ(nonExistentId, -1);

	// Look up a global type from Mod1
	int chanId = prog.findType("", "chan", 0);
	ASSERT_TRUE(prog.typeValid(chanId));
	EXPECT_EQ(prog.types[chanId].mod, prog.global);
}

// Test type lookup with qualified names
TEST(ProgramTest, QualifiedTypeLookup) {
	Program prog = createTestProgram();

	// Look up Mod1.Type1 from anywhere
	int type1Id = prog.findType("Mod1", "Type1");
	ASSERT_TRUE(prog.typeValid(type1Id));
	EXPECT_EQ(prog.types[type1Id].mod, 0);

	// Look up Mod2.Type3 from anywhere
	int type3Id = prog.findType("Mod2", "Type3");
	ASSERT_TRUE(prog.typeValid(type3Id));
	EXPECT_EQ(prog.types[type3Id].mod, 1);

	// Look up a non-existent qualified name
	int nonExistentId = prog.findType("Mod1", "NonExistent");
	EXPECT_EQ(nonExistentId, -1);

	// Look up a non-existent module
	int badModuleId = prog.findType("NonExistentMod", "Type1");
	EXPECT_EQ(badModuleId, -1);
}

// Test type access by ID
TEST(ProgramTest, TypeAccess) {
	Program prog = createTestProgram();

	// Look up a type
	int typeId = prog.findType("", "Type1", 0);
	ASSERT_TRUE(prog.typeValid(typeId));

	// Access the type 
	const Type &constType = prog.types[typeId];
	EXPECT_EQ(constType.name, "Type1");

	// Modify the type
	Type &mutableType = prog.types[typeId];
	mutableType.name = "ModifiedType";

	// Verify the modification
	EXPECT_EQ(prog.types[typeId].name, "ModifiedType");
}

TEST(ProgramTest, ModuleLookupStaysLocal) {
	Program prog;
	loadGlobalTypes(prog);
	int a = prog.getModule("a");
	int b = prog.getModule("b");
	EXPECT_EQ(prog.findType(a, "wire"), -1);
	int x = prog.createType(a, Type::typeOf("Word"));
	int y = prog.createType(b, Type::typeOf("Word"));
	EXPECT_NE(x, y);
	EXPECT_EQ(prog.findType(a, "Word"), x);
	EXPECT_EQ(prog.findType(b, "Word"), y);

	Decl f("f", {Instance("arg", Signature(Signature::TYPE, x))});
	EXPECT_TRUE(prog.findTerms(a, f).empty());
	int first = prog.createTerm(a, f);
	int other = prog.getTerm(b, f);
	EXPECT_NE(first, other);
	EXPECT_EQ(prog.getTerm(a, f), first);
	EXPECT_TRUE(prog.terms[first].decl.hashed);
	EXPECT_EQ(prog.findTerms(b, f), vector<int>{other});

	int second = prog.getTerm(a, Decl("f", {Instance("arg", Signature(Signature::TYPE, y))}));
	Decl query;
	query.name = "f";
	query.qualified = false;
	EXPECT_EQ(prog.findTerms(a, query), (vector<int>{first, second}));
}

TEST(ProgramTest, InstanceSignaturesPreserveArrayShape) {
	Program prog;
	int mod = prog.getModule("m");
	int id = prog.createType(mod, Type::typeOf("Word"));
	Typename name("Word");
	name.size = {2, 3};
	arithmetic::Instance arg = prog.findInstance(name, "input", mod);
	EXPECT_EQ(arg.name, "input");
	EXPECT_EQ(arg.type, Signature(Signature::TYPE, id, {2, 3}));
	EXPECT_EQ(prog.getTypename(arg).size, name.size);

	Decl f("f", {arg});
	int term = prog.createTerm(mod, f);
	arg.name = "renamed";
	EXPECT_EQ(prog.findTerms(mod, Decl("f", {arg})), vector<int>{term});
	arg.type.bounds = {3, 2};
	EXPECT_TRUE(prog.findTerms(mod, Decl("f", {arg})).empty());
}

TEST(ProgramTest, ArgumentDefaultsDoNotDistinguishOverloads) {
	Signature integer(Signature::INTEGER, 0);
	Instance arg("count", integer, arithmetic::Value::intOf(7));
	Decl original("f", {arg});
	arg.defaultValue = arithmetic::Value::intOf(8);
	EXPECT_EQ(original, Decl("f", {arg}));
}

TEST(ProgramTest, MissingArgumentTypesCompareWithoutArithmeticResolution) {
	Program prog;
	int mod = prog.getModule("m");
	Instance arg = prog.findInstance(Typename("Missing"), "x", mod);
	ASSERT_TRUE(arg.type.empty());
	Decl partial("f", {arg});
	EXPECT_EQ(partial, Decl("f", {arg}));
	arg.type.bounds = {2};
	EXPECT_NE(partial, Decl("f", {arg}));
	arg.type = Signature(Signature::TYPE, prog.createType(mod, Type::typeOf("Word")));
	EXPECT_NE(partial, Decl("f", {arg}));
}

TEST(ProgramTest, GetTermCompletesExistingDeclaration) {
	Program prog;
	int mod = prog.getModule("m");
	Decl partial;
	partial.name = "f";
	partial.qualified = false;
	int id = prog.getTerm(mod, partial);
	Decl complete("f", {});
	EXPECT_EQ(prog.getTerm(mod, complete), id);
	EXPECT_TRUE(prog.terms[id].decl.qualified);
	EXPECT_TRUE(prog.terms[id].decl.hashed);
	EXPECT_EQ(prog.findTerms(mod, complete), vector<int>{id});
}

TEST(ProgramTest, TypeIdsSurviveInterleavedRegistration) {
	Program prog;
	int a = prog.getModule("a");
	int b = prog.getModule("b");
	int x = prog.createType(a, Type::typeOf("Word"));
	int y = prog.createType(b, Type::typeOf("Word"));
	int pair = prog.createType(a, Type::typeOf("Pair", {
		Instance("first", Signature(Signature::TYPE, x)), Instance("second", Signature(Signature::TYPE, y))
	}));
	Decl method("combine", {Instance("other", Signature(Signature::TYPE, y))}, pair, x);
	int term = prog.createTerm(a, method);

	size_t capacity = prog.types.elems.capacity();
	for (size_t i = 0; i <= capacity; i++) {
		prog.createType(b, Type::typeOf("Extra" + std::to_string(i)));
	}

	EXPECT_EQ(prog.mods[a].types, (vector<int>{x, pair}));
	EXPECT_EQ(prog.mods[b].types.front(), y);
	EXPECT_EQ(prog.findType("a", "Word"), x);
	EXPECT_EQ(prog.findType("b", "Word"), y);
	EXPECT_EQ(prog.getTypename(x).mod, "a");
	EXPECT_EQ(prog.getTypename(y).mod, "b");
	const Type &stored = prog.types[pair];
	ASSERT_EQ(stored.members.size(), 2u);
	EXPECT_EQ(stored.members[0].type.id, x);
	EXPECT_EQ(stored.members[1].type.id, y);
	EXPECT_EQ(prog.terms[term].decl.ret, pair);
	EXPECT_EQ(prog.findTerms(a, method), vector<int>{term});
	Prototype proto = prog.getPrototype(term);
	EXPECT_EQ(proto.recv, "Word");
	EXPECT_EQ(prog.findDecl(proto), method);
}

TEST(ProgramTest, QualifiedFreeTermsHaveNoReceiver) {
	Program prog;
	int a = prog.getModule("a");
	int b = prog.getModule("b");
	EXPECT_TRUE(prog.findInstance(Typename("missing"), "x", a).type.empty());
	EXPECT_EQ(Decl().ret, -1);
	EXPECT_FALSE(prog.typeValid(-1));
	EXPECT_FALSE(prog.typeValid(0));
	EXPECT_EQ(prog.findType(a, "missing"), -1);
	EXPECT_EQ(prog.findType(b, "missing"), -1);

	Prototype fa("a.f()");
	Prototype fb("b.f()");
	EXPECT_EQ(prog.findDecl(fa).recv, -1);
	EXPECT_EQ(prog.findDecl(fb).recv, -1);
	int first = prog.getTerm(fa);
	int second = prog.getTerm(fb);
	EXPECT_EQ(prog.terms[first].mod, a);
	EXPECT_EQ(prog.terms[second].mod, b);
	EXPECT_EQ(prog.findTerms(fa), vector<int>{first});
	EXPECT_EQ(prog.findTerms(fb), vector<int>{second});
}

TEST(ProgramIdentity, VariantIndicesAreLocalToTheirTerms) {
	Program prog;
	int a = prog.createTerm(prog.getModule("A"), Term("f", {}));
	int b = prog.createTerm(prog.getModule("B"), Term("f", {}));
	for (int term : {a, b}) {
		prog.terms[term].createVariant(Variant("source", term));
		prog.terms[term].createVariant(Variant("target", term, 0));
	}
	VariantId left{a, 1}, right{b, 1};
	EXPECT_NE(left, right);
	prog.terms[a].impl.push_back(right);
	prog.terms[b].createVariant(Variant("extra", b, 1));

	const Program &view = prog;
	ASSERT_TRUE(view.varValid(left));
	ASSERT_TRUE(view.varValid(right));
	EXPECT_FALSE(view.varValid({a, 2}));
	EXPECT_TRUE(view.varValid({b, 2}));
	EXPECT_FALSE(view.varValid({a, -1}));
	EXPECT_FALSE(view.varValid({}));
	EXPECT_EQ(view.varAt(left).as<int>(), a);
	EXPECT_EQ(view.varAt(view.terms[a].impl.at(0)).as<int>(), b);
	for (VariantId child : {left, right}) {
		VariantId parent{child.term, view.varAt(child).super};
		ASSERT_TRUE(view.varValid(parent));
		EXPECT_EQ(view.varAt(parent).as<int>(), child.term);
		EXPECT_EQ(view.varAt(parent).derived, vector<int>{child.var});
	}
}

TEST(ProgramIdentity, TermIdsSurviveRegistryGrowth) {
	Program prog;
	int a = prog.getModule("A");
	int b = prog.getModule("B");
	int word = prog.createType(a, Type::typeOf("Word"));
	Decl plain("f", {});
	Decl overload("f", {Instance("arg", Signature(Signature::TYPE, word))});
	int first = prog.getTerm(a, plain);
	int other = prog.getTerm(b, plain);
	int second = prog.getTerm(a, overload);
	prog.terms[first].createVariant(Variant("test", 10));
	prog.terms[other].createVariant(Variant("test", 20));
	prog.terms[second].createVariant(Variant("test", 30));
	prog.terms[second].impl.push_back({other, 0});

	for (int i = 0; i < 256; i++) {
		prog.createTerm(b, Term("extra" + std::to_string(i), {}));
	}

	EXPECT_EQ(prog.getTerm(a, plain), first);
	EXPECT_EQ(prog.getTerm(b, plain), other);
	EXPECT_EQ(prog.getTerm(a, overload), second);
	EXPECT_EQ(prog.mods[a].terms, (vector<int>{first, second}));
	EXPECT_EQ(prog.getPrototype(second).mod, "A");
	EXPECT_EQ(prog.getPrototype(other).mod, "B");
	EXPECT_EQ(prog.varAt({first, 0}).as<int>(), 10);
	EXPECT_EQ(prog.varAt({other, 0}).as<int>(), 20);
	EXPECT_EQ(prog.varAt({second, 0}).as<int>(), 30);
	EXPECT_EQ(prog.varAt(prog.terms[second].impl.at(0)).as<int>(), 20);
	EXPECT_FALSE(prog.termValid(-1));
	EXPECT_FALSE(prog.termValid((int)prog.terms.size()));
}

TEST(ProgramIdentity, GlobalAndModuleTraversalFollowRegistrationOrder) {
	Program prog;
	prog.getModule("empty");
	int a = prog.getModule("A");
	prog.getModule("gap");
	int b = prog.getModule("B");
	EXPECT_TRUE(prog.terms.empty());
	int first = prog.createTerm(a, Term("f", {}));
	int other = prog.createTerm(b, Term("f", {}));
	int second = prog.createTerm(a, Term("g", {}));

	const Program &view = prog;
	vector<int> visited;
	for (auto it = view.terms.begin(); it != view.terms.end(); ++it) {
		visited.push_back((int)it.index);
		EXPECT_EQ(&*it, &view.terms[it.index]);
	}
	EXPECT_EQ(visited, (vector<int>{first, other, second}));
	EXPECT_EQ(view.mods[a].terms, (vector<int>{first, second}));
	EXPECT_EQ(view.mods[b].terms, vector<int>{other});
	EXPECT_TRUE(view.mods[prog.findModule("gap")].terms.empty());
}
