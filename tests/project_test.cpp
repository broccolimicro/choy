#include <gtest/gtest.h>
#include <bok/project.h>
#include <chrono>

using namespace bok;

TEST(ProjectSave, SelectionLimitsWhichVariantsReachTheWriter) {
	Program prog;
	int a = prog.getModule("A");
	int b = prog.getModule("B");
	int first = prog.createTerm(a, Term("f", {}));
	int other = prog.createTerm(b, Term("f", {}));
	int second = prog.createTerm(a, Term("g", {}));
	for (int term : {first, second, other}) {
		prog.termAt(term).createVariant(Variant("test"));
	}
	prog.termAt(first).createVariant(Variant("test", {}, 0));

	auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
	auto root = fs::temp_directory_path() / ("bok-save-" + std::to_string(stamp));
	ASSERT_TRUE(fs::create_directory(root));
	Project project(root);
	project.rootDir = root;
	static vector<VariantId> written;
	written.clear();
	project.pushDialect("test", {}, nullptr, nullptr);
	project.pushFiletype("test", "out", nullptr, nullptr,
		[](fs::path path, Project &, const Filetype &, const Program &program, VariantId id) {
			EXPECT_EQ(path.parent_path().filename(), program.getPrototype(id.term).mod);
			written.push_back(id);
		});

	EXPECT_FALSE(project.saveModule(prog, -1));
	EXPECT_FALSE(project.saveTerm(prog, -1));
	EXPECT_FALSE(project.saveVariant(prog, {second, 1}));
	EXPECT_TRUE(written.empty());

	EXPECT_TRUE(project.saveVariant(prog, {first, 0}));
	EXPECT_EQ(written, (vector<VariantId>{{first, 0}}));
	written.clear();
	EXPECT_TRUE(project.saveTerm(prog, first));
	EXPECT_EQ(written, (vector<VariantId>{{first, 1}}));
	written.clear();
	EXPECT_TRUE(project.saveModule(prog, a));
	EXPECT_EQ(written, (vector<VariantId>{{first, 1}, {second, 0}}));
	written.clear();
	EXPECT_TRUE(project.save(prog));
	EXPECT_EQ(written, (vector<VariantId>{{first, 1}, {second, 0}, {other, 0}}));
	fs::remove_all(root);
}
