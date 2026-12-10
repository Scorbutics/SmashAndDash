// The names of an old save read with the keys of its lands (Gameplay/Data/LandNames.h) : ctest -R sad_land_names
#include <cstdio>
#include <string>
#include <vector>
#include "Data/LandNames.h"

namespace {
	int failures = 0;
	void Expect(const std::string& name, const bool claim, const std::string& wanted) {
		static const auto keys = std::vector<std::string>{ "pinceaux", "racines", "forges", "marees", "vallee" };
		const auto got = landnames::Old(name, claim, keys);
		if (got != wanted) {
			std::printf("%s %s : %s, not %s\n", claim ? "claim" : "variable", name.c_str(), got.c_str(), wanted.c_str());
			failures++;
		}
	}
}

int main() {
	// The variables
	Expect("petit_1_0", false, "petit_racines_0");
	Expect("petit_4_1", false, "petit_vallee_1");
	Expect("croquis2_conf_teinte", false, "croquis_racines_conf_teinte");
	Expect("croquis1_pot_3", false, "croquis_pinceaux_pot_3");
	Expect("croquis0_traits", false, "croquis0_traits");          // the first Croquis : no land
	Expect("traits_3", false, "traits_marees");
	Expect("passage_9", false, "passage_9");                      // not of a land
	Expect("season_31_30", false, "season_31_30");
	Expect("petit_9_0", false, "petit_9_0");                      // a number out of the lands : as it is
	// (a claim is not a variable : the same name, its own rules)
	Expect("chef_2", false, "chef_2");
	// The claims
	Expect("chef_2", true, "chef_forges");
	Expect("chef_ouvert_0", true, "chef_ouvert_pinceaux");
	Expect("palette_4", true, "palette_vallee");
	Expect("palette_chateau_1", true, "palette_chateau_racines");
	Expect("poste_3", true, "poste_marees");
	Expect("maitrise_0", true, "maitrise_pinceaux");
	Expect("depart_choix_2", true, "depart_choix_forges");
	Expect("rang_2_2", true, "rang_forges_2");
	Expect("rep_1_w_257_253_3", true, "rep_racines_w_257_253_3");
	Expect("croquis_terre_1", true, "croquis_terre_pinceaux");
	Expect("note_croquis_4", true, "note_croquis_marees");
	Expect("note_croquis_0", true, "note_croquis_0");             // the first Croquis
	Expect("note_campement_3_24", true, "note_campement_marees_24");
	Expect("croquis_1", true, "croquis_1");                       // the first Croquis finished
	Expect("teinte_2", true, "teinte_2");                         // a tint : of a season, not of a land
	Expect("tache_w_257_253_3", true, "tache_w_257_253_3");
	Expect("chef_7", true, "chef_7");
	// Joined as written in [Lands]
	if (landnames::Join({ "a", "b" }) != "a b" || !landnames::Join({}).empty()) {
		std::printf("Join\n");
		failures++;
	}
	std::printf(failures == 0 ? "land names : ok\n" : "land names : %d failures\n", failures);
	return failures == 0 ? 0 : 1;
}
