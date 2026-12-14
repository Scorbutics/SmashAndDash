#pragma once
#include <string>

// The game started again in a save (the Tomes : a page turned, Tomes.h ; the packs of a world are laid once a game, packs::UseWorld) :
// natively the process replaces itself (its command line, SAD_SAVE the save : no title) ; on the web the saves are stored, then the page
// loads again in that save (shell.html : sessionStorage SAD_SAVE_ONCE). Returns only when it cannot (said in "error")
void RestartInSave(const std::string& save, std::string& error);
