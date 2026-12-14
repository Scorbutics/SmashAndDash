#pragma once
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

// The packs laid over the files of the game (ska::Assets::layer) : the Kanto pack over the public base, and others over them, the last
// one on top (packs/kanto/README.md). Chosen by SAD_PACKS=<folder>[:<folder>...] (";" too), else by the file packs.txt of the game
// (a folder a line, "#" a note ; kept out of git : what this copy of the game plays) ; none : the base alone. Plain C++.
//
// A pack says what it is in <folder>/pack.ini, the base in Data/Packs/base.ini :
//   [Pack]
//   id=kanto
//   species=1-151        the species it adds (their ids its own : no other pack nor the base has them ; "1-151,160")
//   items=               the items it adds, the same way
//   sprites=             the pictures of skills it adds (Sprites/Fight/<id>.png, the "id" of a skill : Data/Skills/<key>.ini), the same
//                        way. Its skills are its own files Data/Skills/<key>.ini (a key no pack below has : one they have it replaces) ;
//                        its species may name any skill of the base and of the packs under it
//   requires=kanto       the packs it reuses (their species, their skills, their pictures), "," between : played only above them
//   roster=exclusive     played alone : the lists the packs add to (Data/Packs/merge.txt) are its own only, those of the base and
//                        the packs below it cut (when it has that list) ; "merge" (the default) : added to them
//   packs=packs/<land>   (the base's only) the packs that come with the game, "," between : always laid first, under those chosen
//                        (SAD_PACKS, packs.txt) ; one of them left out by "-<its folder's name>" among those chosen ("-<land>")
// A file of the base it has too (a picture, a name, an item) it replaces : not an id it adds.
namespace packs {
	struct Range {
		int first = 0;
		int last = 0;
	};

	struct Pack {
		std::string id;
		std::string root;
		std::vector<Range> species;
		std::vector<Range> items;
		std::vector<Range> sprites;
		std::vector<std::string> required;
		bool exclusive = false;
		// (The base's : the packs that come with the game)
		std::vector<std::string> builtin;
		// The keys of the lands it has files of (<root>/Data/World/lands/<key>.miniska ; Use)
		std::vector<std::string> lands;
	};

	// The folders of the packs, from the bottom one to the top one : those of "asked" (SAD_PACKS) when given, else those of "file"
	std::vector<std::string> Roots(const char* asked, const std::optional<std::string>& file);

	// The folders laid over the base, from the bottom one up : the packs that come with the game ("builtin") but those left out by
	// "-<folder's name>" in "chosen", then the others of "chosen" (one of the builtin named again : once)
	std::vector<std::string> Laid(const std::vector<std::string>& builtin, const std::vector<std::string>& chosen);

	// A pack from its pack.ini (nothing : its folder's name its id, it adds nothing, it merges)
	Pack Read(const std::string& root, const std::optional<std::string>& ini);

	// Two of them adding the same ids (the base first) : what is wrong, nothing when they agree
	std::vector<std::string> Conflicts(const std::vector<Pack>& packs);

	// The owner of a species : the id of the pack that adds it ("" : none)
	std::string OwnerOf(const std::vector<Pack>& packs, int species);

	// The packs of this game laid over its files (SAD_PACKS, packs.txt ; Data/Packs/merge.txt), before any of them is read : the base
	// first, then those laid over it (a pack whose ids another one below it has is left out, said in "errors")
	std::vector<Pack> Use(std::vector<std::string>& errors);

	// The packs in play (Use, then UseWorld), the base first
	const std::vector<Pack>& InPlay();
	// The packs installed (Use : all of them, whatever the world played), the base first
	const std::vector<Pack>& Installed();

	// The Tomes (docs/future-steps.md) : a world is made of some of the lands installed, picked by its seed in secret. A land pack brings a
	// land no pack under it has (its file Data/World/lands/<key>.miniska) ; the others (species, a look, a land's file changed) are in every
	// world. The ids of the land packs of "packs" (the base first), from the bottom up
	std::vector<std::string> LandPacks(const std::vector<Pack>& packs);
	// The land packs of a new world of this seed : "count" of the land packs of "installed" (0, or as many or more : all), the same on every
	// platform, from the bottom up ; one with the land packs it requires (requires= : a land that borrows the faction of another, its LIKE),
	// or not at all. "recent" : the packs of the last worlds, the last one first : the others first, then the longest not played (the Tomes)
	std::vector<std::string> Pick(const std::vector<Pack>& installed, std::int64_t seed, int count, const std::vector<std::vector<std::string>>& recent = {});
	// The ids of a new world's [World] packs : the packs installed but the land packs not picked
	std::string Chosen(const std::vector<Pack>& installed, const std::vector<std::string>& picked);
	// The land packs installed that are not of a world ([World] packs : those it was made with ; empty, a save of before the packs : all
	// in it) : not laid while it is played, as left out ("-<land>") ; a land pack installed after the world was made waits for the next one
	std::vector<std::string> Apart(const std::vector<Pack>& installed, const std::string& recorded);
	// The packs laid over the files again, those installed but "apart" (none : all) : before the world of a save is generated or played,
	// no thread reading ; the lands are then gathered again (World/Hooks/ScriptHooks UseLandOrder). A pack apart is still laid for what
	// its chromis are made of (its species and their pictures, cries, pages of the Carnet ; its skills and their pictures) : a chromis
	// that crossed a page from a world it was in keeps them (the Tomes), nothing of it is placed nor met. Its errors as Use's
	void UseWorld(const std::vector<std::string>& apart, std::vector<std::string>& errors);
	// The land packs apart in the world played (UseWorld)
	const std::vector<std::string>& Away();

	// The words a pack needs and that no pack under it is ("" : none), in the order of its requires=
	std::vector<std::string> Unmet(const std::vector<Pack>& below, const Pack& pack);

	// The words of a lexicon over another one : each word of "top" replaces the one of "below", the others kept (in the order of below, then
	// the new ones of top)
	std::vector<std::pair<std::string, std::string>> Over(std::vector<std::pair<std::string, std::string>> below, const std::vector<std::pair<std::string, std::string>>& top);

	// The words of the packs (Data/Ui/lexicon.ini [Words] of the base and of each pack, word by word : a pack's word replaces the one under
	// it, a word it does not have is the one under it ; a pack played alone too) : "{creature}" in a text is the word "creature" of the
	// lexicon. Filled into the scripts and the data as they are read (Use : ska::Assets::filter), so wrapped and measured as shown ;
	// a key the lexicon does not have is left as it is
	std::string Fill(const std::string& text, const std::vector<std::pair<std::string, std::string>>& words);
	// The words of a lexicon file
	std::vector<std::pair<std::string, std::string>> Words(const std::optional<std::string>& lexicon);
	// A word of the lexicon in play (the C++ texts the player reads) ; the key itself when there is none
	std::string Word(const std::string& key);

	// The packs a save is played with ([World] packs of its trainer.ini : their ids, "," between, the base not among them) : those it
	// had ("before"), then those in play it did not have. Once a pack has been played, the save may hold what it adds
	std::string Record(const std::vector<Pack>& inPlay, const std::string& before);
	// The packs of a save not in play : it is not played without them (a save with no packs written, from before the packs : none)
	std::vector<std::string> Missing(const std::string& recorded, const std::vector<Pack>& inPlay);
}
