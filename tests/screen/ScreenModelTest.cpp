// The screens described by the scripts : ctest -R sad_screen
#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include "doctest.h"
#include <sstream>
#include "Game/Gameplay/Data/Palette.h"
#include "Game/Gameplay/Data/ScreenModel.h"

namespace {
	struct Fixture {
		std::shared_ptr<int> script = std::make_shared<int>(0);
		Ui::ScreenModel screen;
		Fixture() { REQUIRE(screen.open(script, 1280, 720)); }
		int item(const std::string& key, int x, int y, int w, int h, int parent = 0) {
			auto node = Ui::ScreenNode{};
			node.kind = Ui::NodeKind::Item;
			node.key = key;
			node.parent = parent;
			node.box = { x, y, w, h };
			return screen.add(node);
		}
		std::string next() {
			const auto event = screen.next();
			return event.kind + " " + event.value;
		}
	};
}

TEST_CASE_FIXTURE(Fixture, "A list beside a short grid") {
	for (auto i = 0; i < 6; i++) {
		item("t" + std::to_string(i), 16, 48 + i * 80, 290, 74);
	}
	for (auto i = 0; i < 2; i++) {
		item("b" + std::to_string(i), 326 + i * 140, 48, 134, 90);
	}
	CHECK(screen.focused() == "t0");
	screen.move(0, 1);
	CHECK(next() == "focus t1");
	for (auto i = 0; i < 4; i++) { screen.move(0, 1); }
	CHECK(next() == "focus t5");
	CHECK_FALSE(screen.ready());
	screen.move(0, 1);
	CHECK(next() == "edge down");
	// No cell in front : the nearest one
	screen.move(1, 0);
	CHECK(next() == "focus b0");
	screen.move(1, 0);
	CHECK(next() == "focus b1");
	screen.move(1, 0);
	CHECK(next() == "edge right");
	screen.move(-1, 0);
	screen.move(-1, 0);
	CHECK(next() == "focus t0");
}

TEST_CASE_FIXTURE(Fixture, "The last layer alone is played, its focus is its own") {
	item("a", 0, 0, 100, 100);
	screen.choose();
	screen.push();
	CHECK_FALSE(screen.ready());
	item("b", 200, 0, 100, 100);
	// (Over the item of the layer below : beside, for this one)
	screen.pointAt(50, 50, true, true);
	CHECK(next() == "back ");
	screen.choose();
	CHECK(next() == "choose b");
	screen.pop();
	CHECK(screen.focused() == "a");
}

TEST_CASE_FIXTURE(Fixture, "Built again, the focus is kept ; gone, the first one has it") {
	item("a", 0, 0, 10, 10);
	item("b", 0, 20, 10, 10);
	screen.focus("b");
	screen.clear();
	item("a", 0, 0, 10, 10);
	item("b", 0, 20, 10, 10);
	CHECK(screen.focused() == "b");
	screen.clear();
	item("a", 0, 0, 10, 10);
	CHECK(screen.focused() == "a");
	CHECK_THROWS(item("a", 0, 0, 1, 1));
	CHECK_THROWS(item("c", 0, 0, 1, 1, 9999));
}

TEST_CASE_FIXTURE(Fixture, "The mouse : it moves the focus, a still one does not") {
	const auto parent = item("a", 100, 100, 100, 100);
	item("b", 10, 10, 20, 20, parent);
	screen.pointAt(115, 115, false, false);
	CHECK_FALSE(screen.ready());
	screen.pointAt(115, 115, true, false);
	CHECK(next() == "focus b");
	screen.pointAt(115, 115, false, true);
	CHECK(next() == "choose b");
}

TEST_CASE_FIXTURE(Fixture, "It closes with its script, another one cannot take it before") {
	const auto other = std::make_shared<int>(0);
	CHECK_FALSE(screen.open(other, 1, 1));
	script.reset();
	CHECK(screen.orphan());
	CHECK(screen.open(other, 1280, 720));
	screen.close();
	CHECK(screen.ready());
	CHECK(next() == "closed ");
	CHECK(item("a", 0, 0, 1, 1) == 0);
}

TEST_CASE_FIXTURE(Fixture, "The size of the screen changes") {
	screen.update(16, 1280, 720);
	CHECK_FALSE(screen.ready());
	screen.update(16, 720, 1280);
	CHECK(next() == "resize ");
}

TEST_CASE("The colours") {
	CHECK(Ui::ParseColor("#ff000080").a == 128);
	CHECK(Ui::ParseColor("#ff0000").a == 255);
	CHECK_THROWS(Ui::ParseColor("red"));
	CHECK_THROWS(Ui::ParseColor("#gg0000"));
}

TEST_CASE_FIXTURE(Fixture, "A tap is a focus and a choice : the screen built again between them keeps the choice") {
	item("a", 0, 0, 10, 10);
	item("b", 0, 20, 10, 10);
	screen.pointAt(5, 25, true, true);
	CHECK(next() == "focus b");
	screen.clear();
	item("a", 0, 0, 10, 10);
	item("b", 0, 20, 10, 10);
	CHECK(next() == "choose b");
}

TEST_CASE_FIXTURE(Fixture, "A group keeps the keys, an item adjusted keeps left and right") {
	auto left = Ui::ScreenNode{};
	left.kind = Ui::NodeKind::Item;
	left.key = "tab";
	left.box = { 0, 0, 10, 10 };
	screen.add(left);
	auto row = left;
	row.key = "row";
	row.group = "content";
	row.adjustable = true;
	row.box = { 100, 0, 50, 10 };
	const auto id = screen.add(row);
	auto bar = Ui::ScreenNode{};
	bar.kind = Ui::NodeKind::Bar;
	bar.slider = true;
	bar.parent = id;
	bar.box = { 10, 0, 20, 10 };
	screen.add(bar);
	screen.move(1, 0);
	CHECK(next() == "edge right");
	screen.pointAt(125, 5, false, true);
	CHECK(next() == "focus row");
	CHECK(next() == "slide row");
	CHECK(screen.slid() == 75);
	screen.move(-1, 0);
	CHECK(next() == "edge left");
	screen.pointAt(103, 5, false, true);
	CHECK(next() == "choose row");
}

TEST_CASE_FIXTURE(Fixture, "A click beside the items of a layer over the others goes back") {
	item("a", 0, 0, 10, 10);
	screen.pointAt(500, 500, true, true);
	CHECK_FALSE(screen.ready());
	screen.push();
	item("b", 100, 100, 10, 10);
	screen.pointAt(500, 500, true, false);
	CHECK_FALSE(screen.ready());
	screen.pointAt(500, 500, false, true);
	CHECK(next() == "back ");
}

TEST_CASE_FIXTURE(Fixture, "A time limit gives an event once, a key of an item chooses it") {
	auto node = Ui::ScreenNode{};
	node.kind = Ui::NodeKind::Item;
	node.key = "a";
	screen.add(node);
	node.key = "b";
	node.hotkey = 2;
	node.box = { 100, 0, 10, 10 };
	screen.add(node);
	screen.limit(100);
	screen.update(60, 1280, 720);
	CHECK_FALSE(screen.ready());
	screen.update(60, 1280, 720);
	CHECK(next() == "timeout ");
	screen.update(600, 1280, 720);
	CHECK_FALSE(screen.ready());
	screen.press(3);
	CHECK_FALSE(screen.ready());
	screen.press(2);
	CHECK(next() == "focus b");
	CHECK(next() == "choose b");
}

TEST_CASE("The theme : its colours and its panels by name") {
	auto file = std::istringstream{ "; a comment\n[Color]\nink = #1b1712\nshade = #00000080\n\n[Panel]\npaper = panel_small.png\n" };
	auto theme = Ui::Palette{};
	theme.read(file);
	CHECK(theme.color("ink").r == 0x1b);
	CHECK(theme.panel("paper") == "panel_small.png");
	CHECK(theme.parse("ink/50").a == 127);
	CHECK(theme.parse("shade").a == 0x80);
	CHECK(theme.parse("#ffffff").g == 255);
	CHECK_THROWS(theme.parse("nothing"));
	CHECK_THROWS(theme.parse("ink/"));
	CHECK_THROWS(theme.panel("ink"));
	auto twice = std::istringstream{ "[Color]\nink = #000000\n" };
	CHECK_THROWS(theme.read(twice));
}

TEST_CASE("What the game gives to a screen is kept when it is built again, and goes to the nodes put in it") {
	auto screen = Ui::ScreenModel{};
	screen.open({}, 100, 100);
	screen.set("hp", 0.5F);
	auto parent = Ui::ScreenNode{};
	parent.kind = Ui::NodeKind::Item;
	parent.key = "box";
	parent.bindShown = "hp";
	auto child = Ui::ScreenNode{};
	child.parent = screen.add(parent);
	CHECK(screen.find(screen.add(child))->bindShown == "hp");
	CHECK(screen.itemBox("box") != nullptr);
	screen.clear();
	CHECK(screen.itemBox("box") == nullptr);
	CHECK(screen.value("hp", 0.F) == 0.5F);
	CHECK(screen.value("other", 2.F) == 2.F);
}
