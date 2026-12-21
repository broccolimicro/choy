#include <gtest/gtest.h>
#include <common/text.h>
#include <bok/expand.h>

using namespace bok;
using arithmetic::Signature;

// Helper function to create a program with nested types for testing
Program createNestedTypesProgram() {
	Program prog;

	// Create a module
	int modIdx = prog.getModule("TestModule");

	// Create a leaf type (no members)
	Type leafType = Type::typeOf("Leaf");
	int leafIdx = prog.createType(modIdx, leafType);

	// Create a branch type with leaf members
	Type branchType = Type::typeOf("Branch");
	branchType.members.push_back(Instance("leaf1", Signature(Signature::TYPE, leafIdx)));
	branchType.members.push_back(Instance("leaf2", Signature(Signature::TYPE, leafIdx)));
	int branchIdx = prog.createType(modIdx, branchType);

	// Create a root type with branch and leaf members
	Type rootType = Type::typeOf("Root");
	rootType.members.push_back(Instance("branch1", Signature(Signature::TYPE, branchIdx)));
	rootType.members.push_back(Instance("branch2", Signature(Signature::TYPE, branchIdx)));
	rootType.members.push_back(Instance("leaf3", Signature(Signature::TYPE, leafIdx)));
	prog.createType(modIdx, rootType);

	return prog;
}

// Test basic variable expansion
TEST(ExpandTest, Leaves) {
	Program prog = createNestedTypesProgram();
	VariableExpander expander(prog);
		
	int leafIdx = prog.findType("", "Leaf", 0);
	expander.registerType(leafIdx);

	// Create an instance of the Root type
	int rootTypeId = prog.findType("", "Root", 0);
	Instance rootInst("rootVar", Signature(Signature::TYPE, rootTypeId));

	// Start the expansion from the root instance
	expander.start(rootInst);

	// Collect all the expanded variables
	std::vector<std::string> expandedNames;
	while (!expander.done()) {
		Instance inst = expander.next();
		expandedNames.push_back(inst.name);
	}
 
	EXPECT_EQ(expandedNames.size(), 5u);
	EXPECT_EQ(expandedNames[0], "rootVar.branch1.leaf1");
	EXPECT_EQ(expandedNames[1], "rootVar.branch1.leaf2");
	EXPECT_EQ(expandedNames[2], "rootVar.branch2.leaf1");
	EXPECT_EQ(expandedNames[3], "rootVar.branch2.leaf2");
	EXPECT_EQ(expandedNames[4], "rootVar.leaf3");
}

// Test basic variable expansion
TEST(ExpandTest, Branches) {
	Program prog = createNestedTypesProgram();
	VariableExpander expander(prog);
		
	int leafIdx = prog.findType("", "Branch", 0);
	expander.registerType(leafIdx);

	// Create an instance of the Root type
	int rootTypeId = prog.findType("", "Root", 0);
	Instance rootInst("rootVar", Signature(Signature::TYPE, rootTypeId));

	// Start the expansion from the root instance
	expander.start(rootInst);

	// Collect all the expanded variables
	std::vector<std::string> expandedNames;
	while (!expander.done()) {
		Instance inst = expander.next();
		expandedNames.push_back(inst.name);
	}
   
	EXPECT_EQ(expandedNames.size(), 2u);
	EXPECT_EQ(expandedNames[0], "rootVar.branch1");
	EXPECT_EQ(expandedNames[1], "rootVar.branch2");
}

// Test basic variable expansion
TEST(ExpandTest, Root) {
	Program prog = createNestedTypesProgram();
	VariableExpander expander(prog);
		
	int leafIdx = prog.findType("", "Root", 0);
	expander.registerType(leafIdx);

	// Create an instance of the Root type
	int rootTypeId = prog.findType("", "Root", 0);
	Instance rootInst("rootVar", Signature(Signature::TYPE, rootTypeId));

	// Start the expansion from the root instance
	expander.start(rootInst);

	// Collect all the expanded variables
	std::vector<std::string> expandedNames;
	while (!expander.done()) {
		Instance inst = expander.next();
		expandedNames.push_back(inst.name);
	}
   
	EXPECT_EQ(expandedNames.size(), 1u);
	EXPECT_EQ(expandedNames[0], "rootVar");
}

// Test basic variable expansion
TEST(ExpandTest, Invalid) {
	Program prog = createNestedTypesProgram();
	VariableExpander expander(prog);
		
	// Create an instance of the Root type
	int rootTypeId = prog.findType("", "Root", 0);
	Instance rootInst("rootVar", Signature(Signature::TYPE, rootTypeId));

	// Start the expansion from the root instance
	expander.start(rootInst);

	// Collect all the expanded variables
	std::vector<std::string> expandedNames;
	while (!expander.done()) {
		Instance inst = expander.next();
		expandedNames.push_back(inst.name);
	}
   
	EXPECT_EQ(expandedNames.size(), 0u);
}

TEST(ExpandTest, DistinguishesTypesAtSameLocalPosition) {
	Program prog;
	int a = prog.getModule("a");
	int b = prog.getModule("b");
	int leaf = prog.createType(a, Type::typeOf("Node"));
	int root = prog.createType(b, Type::typeOf("Node", {Instance("child", Signature(Signature::TYPE, leaf))}));
	VariableExpander members(prog);
	members.registerType(leaf);
	members.start(Instance("root", Signature(Signature::TYPE, root)));
	ASSERT_FALSE(members.done());
	Instance child = members.next();
	EXPECT_EQ(child.name, "root.child");
	EXPECT_EQ(child.type.id, leaf);
	EXPECT_TRUE(members.done());
}
