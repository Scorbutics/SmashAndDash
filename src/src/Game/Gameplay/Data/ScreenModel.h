#pragma once
#include <deque>
#include <map>
#include <memory>
#include <string>
#include <utility>
#include <vector>

// A screen described by a script (game.screen) : the script lays it out once, in layers of nodes, then waits for events. The
// game keeps it, draws it and moves its focus each frame (ScriptScreen) without the script : it is told of what happens only.
// Plain C++ (tests/screen). Its positions are from its parent node, in pixels ; the parent of a node of the screen is 0.
namespace Ui {
	struct Color4 {
		unsigned char r = 0;
		unsigned char g = 0;
		unsigned char b = 0;
		unsigned char a = 255;
	};
	// "#rrggbb" or "#rrggbbaa" (an error else)
	Color4 ParseColor(const std::string& text);

	struct ScreenBox {
		int x = 0;
		int y = 0;
		int w = 0;
		int h = 0;
	};

	enum class NodeKind { Fill, Panel, Item, Text, Sprite, Bar, Image, Sheet, Stretch };

	struct ScreenNode {
		int id = 0;
		int parent = 0;
		// The item it is in, 0 : none
		int item = 0;
		NodeKind kind = NodeKind::Fill;
		// On the screen
		ScreenBox box;
		// The image of a panel, of an item ("" : none), with the focus
		std::string image;
		std::string focusedImage;
		int corner = 12;
		int alpha = 255;
		// An item. The keys move between those of one group ; one that is adjusted keeps left and right for the script
		std::string key;
		std::string group;
		bool adjustable = false;
		// A text, its colour when its item has the focus
		std::string text;
		int size = 16;
		int outline = 0;
		std::string align;
		Color4 color;
		Color4 focusedColor;
		// A sprite, a sheet : its monster
		int monster = 0;
		float scale = 1.F;
		// A bar : the part of it that is filled (0 to 1) ; a slider is set by a click
		float ratio = 0.F;
		bool slider = false;
		// An image : its file
		std::string file;
		// Shown only when its item has the focus ; it moves a little then
		bool onlyFocused = false;
		bool bob = false;
		// A bar that goes to its value over a moment (the part lost stays a while), a text that appears letter by letter : by
		// a name of their own, kept while the screen is built again
		std::string track;
		// The key 1 to 4 that chooses it (0 : none)
		int hotkey = 0;
		// A panel, a stretched image : tinted by its colour. A text : its font (0 text, 1 title, 2 note)
		bool tinted = false;
		int font = 0;
		// A bar filled from its right ; its colour after its ratio (theme : hp.high, hp.middle, hp.low)
		bool fromRight = false;
		bool health = false;
		// A part of an image (w 0 : all of it), x y w h in it
		ScreenBox part;
		// What the game gives each frame, by name (ScreenModel::set) : a text, the ratio of a bar (and what it just lost), a part of
		// its width, its scale ; with the nodes in it : it is shown (a value over 0), moved
		std::string bindText;
		std::string bindRatio;
		std::string bindTrail;
		std::string bindWidth;
		std::string bindScale;
		std::string bindShown;
		std::string bindX;
		std::string bindY;
		// Its colour goes to another one and back, its scale grows and back
		bool pulses = false;
		Color4 pulseColor;
		float swell = 0.F;
		// Where it comes from when its layer appears, pixels
		int slideX = 0;
		int slideY = 0;
	};

	struct ScreenLayer {
		std::vector<ScreenNode> nodes;
		// The key of the item that has the focus ; kept when the layer is built again
		std::string focus;
		unsigned int age = 0;
	};

	struct ScreenEvent {
		std::string kind;
		std::string value;
	};

	class ScreenModel {
	public:
		// False : another script has a screen open. "owner" : the life of the script, the screen closes with it
		bool open(std::weak_ptr<void> owner, int width, int height, bool battle = false);
		// Over a battle : it stays during it (the trainer is held by the battle already)
		bool battle() const { return m_battle; }
		void close();
		bool active() const { return m_active; }
		bool orphan() const { return m_active && m_owner.expired(); }
		int width() const { return m_width; }
		int height() const { return m_height; }

		// The layers : only the last one takes the keys and the mouse
		void push();
		void pop();
		// The nodes of the last layer are forgotten, to be built again (what the player did meanwhile is kept : a tap is a focus
		// and a choice at once)
		void clear();
		const std::vector<ScreenLayer>& layers() const { return m_layers; }

		// Adds a node to the last layer (its box is from its parent) : its id, 0 when the screen is closed
		int add(ScreenNode node);
		ScreenNode* find(int id);
		// What the game gives to its nodes (bind...), kept when it is built again
		void set(const std::string& name, float value) { m_values[name] = value; }
		void setText(const std::string& name, std::string text) { m_texts[name] = std::move(text); }
		float value(const std::string& name, float fallback) const;
		std::string text(const std::string& name) const;
		// The box of an item ("" : none), nullptr when there is none
		const ScreenBox* itemBox(const std::string& key) const;
		// The focus, on an item of the last layer ("" when there is none)
		void focus(const std::string& key);
		std::string focused() const;
		bool hasFocus(const ScreenLayer& layer, const ScreenNode& node) const;

		// What the player does (each frame, the game)
		// (large : the big texts, LargeText.h ; laid out again when it changes, as when the size of the screen does)
		void update(unsigned int elapsed, int width, int height, bool large = false);
		bool large() const { return m_large; }
		void setLarge(bool large) { m_large = large; }
		void move(int dx, int dy);
		void choose();
		void back();
		void pointAt(int x, int y, bool moved, bool clicked);

		// Where the slider was clicked last, percent
		int slid() const { return m_slid; }

		// An event "timeout" after that long without another one being waited for (0 : none)
		void limit(unsigned int time) { m_limit = time; }
		// The key of an item
		void press(int hotkey);

		// What the script waits for : ["timeout", ""], ["slide", key], ["focus", key], ["choose", key], ["edge", left right up down], ["back", ""], ["resize", ""],
		// ["closed", ""]
		bool ready() const { return !m_active || !m_events.empty(); }
		ScreenEvent next();

		// A short message over the screen
		void notice(std::string text);
		const std::string& noticeText() const { return m_notice; }
		unsigned int noticeAge() const { return m_noticeAge; }

	private:
		std::map<std::string, float> m_values;
		std::map<std::string, std::string> m_texts;
		void event(std::string kind, std::string value);
		void setFocus(const std::string& key);
		const ScreenNode* focusedNode() const;

		bool m_active = false;
		bool m_battle = false;
		unsigned int m_limit = 0;
		std::weak_ptr<void> m_owner;
		bool m_large = false;
		int m_width = 0;
		int m_height = 0;
		int m_nextId = 1;
		int m_slid = 0;
		std::vector<ScreenLayer> m_layers;
		std::deque<ScreenEvent> m_events;
		std::string m_notice;
		unsigned int m_noticeAge = 0;
	};
}
