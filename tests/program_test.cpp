#include <gtest/gtest.h>
#include <bok/program.h>

using namespace bok;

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
	TypeId typeIdx1 = prog.createType(modIdx, regularType);
	TypeId typeIdx2 = prog.createType(modIdx, interfaceType);

	// Verify types were added correctly
	EXPECT_EQ(typeIdx1, TypeId(modIdx, 0));
	EXPECT_EQ(typeIdx2, TypeId(modIdx, 1));
	EXPECT_EQ(prog.mods[modIdx].types.size(), 2u);
	EXPECT_EQ(prog.typeAt(typeIdx1).name, "RegularType");
	EXPECT_EQ(prog.typeAt(typeIdx2).name, "InterfaceType");
	EXPECT_EQ(prog.typeAt(typeIdx1).kind, Type::TYPE);
	EXPECT_EQ(prog.typeAt(typeIdx2).kind, Type::INTERFACE);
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

	for (const Type &type : globalMod.types) {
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
	TypeId type1Id = prog.findType("", "Type1", 0);
	TypeId type2Id = prog.findType("", "Type2", 0);

	EXPECT_TRUE(type1Id.defined());
	EXPECT_TRUE(type2Id.defined());
	EXPECT_EQ(type1Id.mod, 0);
	EXPECT_EQ(type1Id.index, 0);
	EXPECT_EQ(type2Id.mod, 0);
	EXPECT_EQ(type2Id.index, 1);

	// Look up a type that doesn't exist in Mod1
	TypeId nonExistentId = prog.findType("", "NonExistent", 0);
	EXPECT_FALSE(nonExistentId.defined());

	// Look up a global type from Mod1
	TypeId chanId = prog.findType("", "chan", 0);
	EXPECT_TRUE(chanId.defined());
	EXPECT_EQ(chanId.mod, prog.global);
}

// Test type lookup with qualified names
TEST(ProgramTest, QualifiedTypeLookup) {
	Program prog = createTestProgram();

	// Look up Mod1.Type1 from anywhere
	TypeId type1Id = prog.findType("Mod1", "Type1");
	EXPECT_TRUE(type1Id.defined());
	EXPECT_EQ(type1Id.mod, 0);

	// Look up Mod2.Type3 from anywhere
	TypeId type3Id = prog.findType("Mod2", "Type3");
	EXPECT_TRUE(type3Id.defined());
	EXPECT_EQ(type3Id.mod, 1);

	// Look up a non-existent qualified name
	TypeId nonExistentId = prog.findType("Mod1", "NonExistent");
	EXPECT_FALSE(nonExistentId.defined());

	// Look up a non-existent module
	TypeId badModuleId = prog.findType("NonExistentMod", "Type1");
	EXPECT_FALSE(badModuleId.defined());
}

// Test type access via TypeId
TEST(ProgramTest, TypeAccess) {
	Program prog = createTestProgram();

	// Look up a type
	TypeId typeId = prog.findType("", "Type1", 0);
	ASSERT_TRUE(typeId.defined());

	// Access the type 
	const Type &constType = prog.typeAt(typeId);
	EXPECT_EQ(constType.name, "Type1");

	// Modify the type
	Type &mutableType = prog.typeAt(typeId);
	mutableType.name = "ModifiedType";

	// Verify the modification
	EXPECT_EQ(prog.mods[typeId.mod].types[typeId.index].name, "ModifiedType");
}

TEST(ProgramTest, ModuleLookupStaysLocal) {
	Program prog;
	loadGlobalTypes(prog);
	int a = prog.getModule("a");
	int b = prog.getModule("b");
	EXPECT_FALSE(prog.findType(a, "wire").defined());
	TypeId x = prog.createType(a, Type::typeOf("Word"));
	TypeId y = prog.createType(b, Type::typeOf("Word"));
	EXPECT_NE(x, y);
	EXPECT_EQ(prog.findType(a, "Word"), x);
	EXPECT_EQ(prog.findType(b, "Word"), y);

	Decl f("f", {Instance(x, "arg")});
	EXPECT_TRUE(prog.findTerms(a, f).empty());
	TermId first = prog.createTerm(a, f);
	TermId other = prog.getTerm(b, f);
	EXPECT_NE(first, other);
	EXPECT_EQ(prog.getTerm(a, f), first);
	EXPECT_TRUE(prog.termAt(first).decl.hashed);
	EXPECT_EQ(prog.findTerms(b, f), vector<TermId>{other});

	TermId second = prog.getTerm(a, Decl("f", {Instance(y, "arg")}));
	Decl query;
	query.name = "f";
	query.qualified = false;
	EXPECT_EQ(prog.findTerms(a, query), (vector<TermId>{first, second}));
}

TEST(ProgramTest, GetTermCompletesExistingDeclaration) {
	Program prog;
	int mod = prog.getModule("m");
	Decl partial;
	partial.name = "f";
	partial.qualified = false;
	TermId id = prog.getTerm(mod, partial);
	Decl complete("f", {});
	EXPECT_EQ(prog.getTerm(mod, complete), id);
	EXPECT_TRUE(prog.termAt(id).decl.qualified);
	EXPECT_TRUE(prog.termAt(id).decl.hashed);
	EXPECT_EQ(prog.findTerms(mod, complete), vector<TermId>{id});
}
