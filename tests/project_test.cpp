#include <gtest/gtest.h>
#include <bok/pass.h>
#include <fstream>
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
		prog.terms[term].createVariant(Variant("test"));
	}
	prog.terms[first].createVariant(Variant("test", {}, 0));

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

TEST(ProjectLoad, RecoversGeneratedFilesByOwnerAcrossDifferentRegistrationOrders) {
	auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
	auto root = fs::temp_directory_path() / ("bok-load-" + std::to_string(stamp));
	ASSERT_TRUE(fs::create_directories(root / "src/unit"));
	Project project(root);
	project.rootDir = root;
	project.modName = "app";

	Program original;
	int unit = original.getModule("app/unit");
	original.createTerm(original.getModule("other"), Term("f", {}));
	int term = original.createTerm(unit, Term("f", {}));
	original.terms[term].createVariant(Variant("source"));
	original.varAt({term, 0}).fromSource = true;

	auto write = [](fs::path path, Project &, const Filetype &, const Program &prog, VariantId id) {
		std::ofstream(path) << prog.varAt(id).as<string>();
	};
	auto load = [](Project &proj, Program &prog, const Source &source) -> vector<int> {
		EXPECT_FALSE(source.isSource);
		EXPECT_EQ(source.modName, source.filetype->level == Filetype::PROJECT ? "app" : "app/unit");
		string value;
		std::ifstream(proj.workDir / source.path) >> value;
		EXPECT_EQ(value, source.filetype->ext);
		int owner = prog.findModule("app/unit");
		if (not prog.modValid(owner)) {
			ADD_FAILURE() << "Missing source module";
			return {};
		}
		int id = prog.getTerm(owner, Decl("f", {}));
		prog.terms[id].createVariant(Variant(value, value, 0));
		return {id};
	};
	project.pushDialect("source", {}, nullptr, nullptr);
	project.pushFiletype("source", "in", nullptr,
		[](Project &, Program &prog, const Source &source) -> vector<int> {
			EXPECT_TRUE(source.isSource);
			int id = prog.createTerm(prog.getModule(source.modName), Term("f", {}));
			prog.terms[id].createVariant(Variant("source"));
			prog.varAt({id, 0}).fromSource = true;
			return {id};
		}, write);
	EXPECT_FALSE(project.saveVariant(original, {term, 0}));
	EXPECT_FALSE(fs::exists(root / "build"));

	for (auto [ext, level] : vector<pair<string, Filetype::ConsolidationLevel>>{
			{"out", Filetype::TERM}, {"mod", Filetype::MODULE}, {"all", Filetype::PROJECT}}) {
		project.pushDialect(ext, {}, nullptr, nullptr);
		project.pushFiletype(ext, ext, nullptr, load, write, level);
		int v = original.terms[term].createVariant(Variant(ext, ext, 0));
		ASSERT_TRUE(project.saveVariant(original, {term, v}));
	}
	auto dir = root / "build/src/unit";
	Prototype proto;
	proto.name = "f";
	EXPECT_TRUE(fs::exists(dir / (proto.mangle(false) + ".out")));
	EXPECT_TRUE(fs::exists(dir / "module.mod"));
	EXPECT_TRUE(fs::exists(root / "build/src/project.all"));

	Program fresh;
	std::ofstream(root / "src/unit/f.in") << "f";
	project.imports.push_back(root / "src/unit/f.in");
	ASSERT_TRUE(project.load(fresh));
	int owner = fresh.findModule("app/unit");
	ASSERT_TRUE(fresh.modValid(owner));
	ASSERT_EQ(fresh.mods[owner].terms.size(), 1u);
	int id = fresh.mods[owner].terms.front();
	EXPECT_NE(id, term);
	EXPECT_EQ(fresh.terms[id].variants.size(), 4u);
	for (string ext : {"out", "mod", "all"}) {
		EXPECT_GT(fresh.terms[id].rfindVariant(ext), 0);
	}
	fs::remove_all(root);
}

TEST(Compilation, LinkAndPassCallbacksUseTheSelectedVariant) {
	Program prog;
	int other = prog.createTerm(prog.getModule("other"), Term("f", {}));
	int target = prog.createTerm(prog.getModule("unit"), Term("f", {}));
	for (int id : {other, target}) {
		prog.terms[id].createVariant(Variant("test"));
		prog.terms[id].createVariant(Variant("test", {}, 0));
	}
	VariantId selected{target, 1};
	prog.varAt(selected).set(prog.getPrototype(other));
	prog.terms[target].impl.push_back({other, 1});
	Project project;
	project.pushDialect("test", {}, nullptr,
		[](const Project &, const Program &prog, VariantId id) {
			return vector<Prototype>{prog.varAt(id).as<Prototype>()};
		});
	auto dialect = project.getDialect(prog.varAt(selected).meta.dialect);
	ASSERT_NE(dialect, nullptr);
	ASSERT_NE(dialect->link, nullptr);
	auto deps = dialect->link(project, prog, selected);
	ASSERT_EQ(deps.size(), 1u);
	EXPECT_EQ(deps.front().mod, "other");
	EXPECT_EQ(deps.front().name, "f");

	Pass pass{};
	pass.ready = [](const PassManager &, const Program &prog, VariantId id, vector<VariantId> &watch) {
		watch = prog.terms[id.term].impl;
		return prog.varAt(watch.at(0)).meta.has("ready");
	};
	pass.exec = [](const PassManager &, Program &prog, VariantId id) {
		prog.varAt(id).meta.set("done");
		return true;
	};
	PassManager manager;
	vector<VariantId> watch;
	EXPECT_FALSE(pass.ready(manager, prog, selected, watch));
	ASSERT_EQ(watch, (vector<VariantId>{{other, 1}}));
	prog.varAt(watch.front()).meta.set("ready");
	ASSERT_TRUE(pass.ready(manager, prog, selected, watch));
	EXPECT_TRUE(pass.exec(manager, prog, selected));
	EXPECT_TRUE(prog.varAt(selected).meta.has("done"));
	EXPECT_FALSE(prog.varAt({target, 0}).meta.has("done"));
	EXPECT_FALSE(prog.varAt({other, 1}).meta.has("done"));
}
