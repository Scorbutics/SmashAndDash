cmake_minimum_required(VERSION 3.9)
project(smash_and_dash)

file(GLOB_RECURSE SOURCES
    src/*.h
    src/*.cpp
)

string(REGEX REPLACE "[^;]*CMakeFiles/[^;]+;?" "" SOURCES "${SOURCES}")

include_directories(src)

# The world generator (plain C++, no engine) : compiled once, for the game and for its test (sad_worldgen_test)
# (With the pure C++ of the chunks : their images, their entity records)
file(GLOB WORLDGEN_SOURCES CONFIGURE_DEPENDS src/Game/Gameplay/World/Generation/*.cpp src/Game/Gameplay/World/Chunks/*.cpp src/Game/Gameplay/World/Dungeon/*.cpp src/Game/Gameplay/World/Borders/*.cpp)
list(REMOVE_ITEM SOURCES ${WORLDGEN_SOURCES})
# The web worker of the chunks : a module of its own (below)
file(GLOB CHUNK_WORKER_SOURCES CONFIGURE_DEPENDS src/Game/Gameplay/World/ChunkWorker/*.cpp)
list(REMOVE_ITEM SOURCES ${CHUNK_WORKER_SOURCES})
# The web worker of the infinite world : a module of its own (below)
file(GLOB WORLD_WORKER_SOURCES CONFIGURE_DEPENDS src/Game/Gameplay/World/WorldWorker/*.cpp)
list(REMOVE_ITEM SOURCES ${WORLD_WORKER_SOURCES})
add_library(smash_and_dash_worldgen OBJECT ${WORLDGEN_SOURCES})
set_target_properties(smash_and_dash_worldgen PROPERTIES POSITION_INDEPENDENT_CODE ON)
# Optimised in a Debug build too : a world takes about 75 s unoptimised (the painted tiles blended at 48 px), against
# 60 s for a run of the agent tools (tools/doctor, the Debug CI) to be ready ; its checks are the golden tests
if(NOT MSVC)
	target_compile_options(smash_and_dash_worldgen PRIVATE $<$<CONFIG:Debug>:-O2>)
endif()

# The sources of the game : compiled without waiting for the engine to be linked (the engine headers are on the include
# path of every target : the root CMakeLists.txt), the game library links them with the engine
add_library(smash_and_dash_objects OBJECT ${SOURCES})
set_target_properties(smash_and_dash_objects PROPERTIES POSITION_INDEPENDENT_CODE ON)

# The game is a library ("libGame") loaded and run by the ska launcher executable (ska_main). On the web, it is linked
# with the engine in the page (ska_web_executable)
if(EMSCRIPTEN)
	add_library(smash_and_dash STATIC $<TARGET_OBJECTS:smash_and_dash_objects> $<TARGET_OBJECTS:smash_and_dash_worldgen>)
else()
	add_library(smash_and_dash SHARED $<TARGET_OBJECTS:smash_and_dash_objects> $<TARGET_OBJECTS:smash_and_dash_worldgen>)
endif()
set_target_properties(smash_and_dash PROPERTIES OUTPUT_NAME Game)
add_dependencies(smash_and_dash ska_main)
set(TARGET_LIBS skalog skabase ska_ai ska_audio ska_core ska_draw ska_gui ska_particle ska_physic_chipmunk ska_script ska_scripting ska_world)
target_link_libraries(smash_and_dash ${TARGET_LIBS})
# (What is declared and never defined fails the link, not the launch)
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
	target_link_options(smash_and_dash PRIVATE -Wl,--no-undefined)
endif()
ska_precompile_std(smash_and_dash_objects smash_and_dash_worldgen)
# The objects get the include directories the engine libraries give to the game (TARGET_PROPERTY : no build order)
foreach(objects smash_and_dash_objects smash_and_dash_worldgen)
	foreach(library ${TARGET_LIBS})
		target_include_directories(${objects} PRIVATE $<TARGET_PROPERTY:${library},INTERFACE_INCLUDE_DIRECTORIES>)
	endforeach()
endforeach()
# (The mathematics of the scripts of the generator : World/Hooks/ScriptHooks)
target_include_directories(smash_and_dash_objects PRIVATE $<TARGET_PROPERTY:skalang_std,INTERFACE_INCLUDE_DIRECTORIES>)

# The game bindings script templates are deployed with the skalang standard library ones (in "std", next to the executables)
add_custom_command(TARGET smash_and_dash POST_BUILD
	COMMAND ${CMAKE_COMMAND} -E copy_directory ${CMAKE_CURRENT_SOURCE_DIR}/scripts ${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/std
	COMMENT "Deploying the game script templates")

if(EMSCRIPTEN)
	# The page of the game : the game directories, the scripts of the standard library and of the bindings ("std", next
	# to the executable : /bin/std)
	# The page takes its colours from the theme of the interface : @ui.<name>@ in shell.html
	set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/../Data/Ui/theme.ini ${CMAKE_CURRENT_SOURCE_DIR}/web/shell.html)
	file(STRINGS ${CMAKE_CURRENT_SOURCE_DIR}/../Data/Ui/theme.ini UI_THEME REGEX "= #")
	file(READ ${CMAKE_CURRENT_SOURCE_DIR}/web/shell.html UI_SHELL)
	foreach(line IN LISTS UI_THEME)
		string(REGEX MATCH "^([^ ]+) = (#[0-9a-fA-F]+)" found "${line}")
		string(REPLACE "@ui.${CMAKE_MATCH_1}@" "${CMAKE_MATCH_2}" UI_SHELL "${UI_SHELL}")
	endforeach()
	file(WRITE ${CMAKE_CURRENT_BINARY_DIR}/shell.html "${UI_SHELL}")
	# The packs laid over the game (src/src/Game/Packs ; -DSAD_PACKS=packs/kanto[;<folder>...], from the bottom one up : a private
	# build, never the public page) : each one in the package as packs/<its folder's name>, packs.txt naming them
	set(SAD_PACKS "" CACHE STRING "The packs laid over the game in the web package (folders, ';' between, the bottom one first)")
	set(SAD_PACK_FILES "")
	set(SAD_PACKS_TXT "# The packs of this package (src/CMakeLists.txt SAD_PACKS)\n")
	# (The packs that come with the game, Data/Packs/base.ini packs= : always in the package, as packs/<name>, laid by the game itself)
	file(STRINGS ${CMAKE_CURRENT_SOURCE_DIR}/../Data/Packs/base.ini SAD_BUILTIN_LINE REGEX "^packs=")
	string(REGEX REPLACE "^packs=" "" SAD_BUILTIN_PACKS "${SAD_BUILTIN_LINE}")
	string(REPLACE "," ";" SAD_BUILTIN_PACKS "${SAD_BUILTIN_PACKS}")
	foreach(pack IN LISTS SAD_BUILTIN_PACKS)
		string(STRIP "${pack}" pack)
		if(pack)
			list(APPEND SAD_PACK_FILES "--preload-file=${CMAKE_CURRENT_SOURCE_DIR}/../${pack}@/${pack}")
		endif()
	endforeach()
	set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/../Data/Packs/base.ini)
	foreach(pack IN LISTS SAD_PACKS)
		get_filename_component(pack_dir "${pack}" ABSOLUTE BASE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/..)
		get_filename_component(pack_name "${pack_dir}" NAME)
		list(APPEND SAD_PACK_FILES "--preload-file=${pack_dir}@/packs/${pack_name}")
		string(APPEND SAD_PACKS_TXT "packs/${pack_name}\n")
	endforeach()
	if(SAD_PACKS)
		file(WRITE ${CMAKE_CURRENT_BINARY_DIR}/packs.txt "${SAD_PACKS_TXT}")
		list(APPEND SAD_PACK_FILES "--preload-file=${CMAKE_CURRENT_BINARY_DIR}/packs.txt@/packs.txt")
	endif()
	ska_web_executable(smash_and_dash_web
		GAME smash_and_dash
		ASSETS_ROOT ${CMAKE_CURRENT_SOURCE_DIR}/..
		ASSETS Data Levels Sprites Sounds Music Fonts Menu Resources Shaders gamesettings.ini
		SHELL ${CMAKE_CURRENT_BINARY_DIR}/shell.html
		# The worlds are generated by the game (in the saves : a world left out is generated again from its seed)
		# --use-preload-cache : index.data kept by the browser (IndexedDB), downloaded again only when its files change (the phones
		# do not keep a file that large in their cache)
		LINK_OPTIONS "--use-preload-cache" "--preload-file=${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/std@/bin/std" "--exclude-file=*/Data/Saves/*/World" "--exclude-file=*/Data/Worlds" ${SAD_PACK_FILES})
	set_target_properties(smash_and_dash_web PROPERTIES OUTPUT_NAME index)
	add_dependencies(smash_and_dash_web skalang_std_scripts)
	# chunk_worker.js, next to the page : it decodes the images of the chunks and repaints their seasons away from the game (ChunkPrepareQueue.cpp)
	add_executable(sad_chunk_worker ${CHUNK_WORKER_SOURCES} src/Game/Gameplay/World/Chunks/ChunkImages.cpp src/Game/Gameplay/World/Chunks/Season.cpp
		src/Game/Gameplay/World/Generation/Noise.cpp)
	set_target_properties(sad_chunk_worker PROPERTIES OUTPUT_NAME chunk_worker SUFFIX ".js" RUNTIME_OUTPUT_DIRECTORY ${CMAKE_RUNTIME_OUTPUT_DIRECTORY})
	target_link_options(sad_chunk_worker PRIVATE -sBUILD_AS_WORKER -sALLOW_MEMORY_GROWTH -sEXPORTED_FUNCTIONS=_prepareChunk)
	add_dependencies(smash_and_dash_web sad_chunk_worker)
	# world_worker.js, next to the page : it writes the chunks of the infinite world away from the game (ChunkGenerator.cpp)
	file(GLOB WORLDGEN_GENERATION_SOURCES CONFIGURE_DEPENDS src/Game/Gameplay/World/Generation/*.cpp src/Game/Gameplay/World/Dungeon/*.cpp src/Game/Gameplay/World/Borders/*.cpp)
	# (With the hooks of the regions, run by skalang : World/Hooks)
	add_executable(sad_world_worker ${WORLD_WORKER_SOURCES} ${WORLDGEN_GENERATION_SOURCES} src/Game/Gameplay/World/Hooks/ScriptHooks.cpp)
	set_target_properties(sad_world_worker PROPERTIES OUTPUT_NAME world_worker SUFFIX ".js" RUNTIME_OUTPUT_DIRECTORY ${CMAKE_RUNTIME_OUTPUT_DIRECTORY})
	target_compile_options(sad_world_worker PRIVATE -O2)
	target_link_options(sad_world_worker PRIVATE -O2 -sBUILD_AS_WORKER -sALLOW_MEMORY_GROWTH -sSTACK_SIZE=1MB -sFORCE_FILESYSTEM
		-sEXPORTED_FUNCTIONS=_setupWorld,_writeChunk)
	add_dependencies(smash_and_dash_web sad_world_worker)
	# (Their files read through ska::Assets, skabase)
	target_link_libraries(sad_chunk_worker skabase)
	target_link_libraries(sad_world_worker skalang_std skalang_bytecode_interpreter skalang_bytecode_generator skalang skalog skabase)
	# The scripts are checked and tested by the desktop build
	return()
endif()

# Static check of the scripts (skalang_check_scripts) : the build fails when a script does not compile
# (syntax, types, calls of the engine and game functions, declared by their templates)
set(GAME_ROOT_DIR ${CMAKE_CURRENT_SOURCE_DIR}/..)
# Scripts only imported by the other scripts (no "run" function)
set(GAME_SCRIPT_MODULES
	${GAME_ROOT_DIR}/Data/Roster/roles.miniska
	${GAME_ROOT_DIR}/Data/Roster/factions.miniska
	${GAME_ROOT_DIR}/Data/Types/types.miniska
	${GAME_ROOT_DIR}/Data/Types/chart.miniska
	${GAME_ROOT_DIR}/Levels/titles.miniska
	${GAME_ROOT_DIR}/Levels/season.miniska
	${GAME_ROOT_DIR}/Levels/hints.miniska
	${GAME_ROOT_DIR}/Levels/envoys.miniska
	${GAME_ROOT_DIR}/Levels/notes.miniska
	${GAME_ROOT_DIR}/Levels/abilities.miniska
	${GAME_ROOT_DIR}/Levels/ground.miniska
	${GAME_ROOT_DIR}/Levels/field.miniska
	${GAME_ROOT_DIR}/Levels/home.miniska
	${GAME_ROOT_DIR}/Levels/blessing.miniska
	${GAME_ROOT_DIR}/Data/World/lands.miniska
	${GAME_ROOT_DIR}/Data/World/land.miniska
	${GAME_ROOT_DIR}/Data/World/layout.miniska
	${GAME_ROOT_DIR}/Data/Craft/recipes.miniska
	${GAME_ROOT_DIR}/Levels/material.miniska
	${GAME_ROOT_DIR}/Levels/loot.miniska
	${GAME_ROOT_DIR}/Levels/revive.miniska
	${GAME_ROOT_DIR}/Levels/dialog.miniska
	${GAME_ROOT_DIR}/Levels/jump_wall.miniska
	${GAME_ROOT_DIR}/Data/Market/peddlers.miniska
	${GAME_ROOT_DIR}/Data/Ui/market.miniska
	${GAME_ROOT_DIR}/Data/Ui/gallery.miniska
	${GAME_ROOT_DIR}/Data/Ui/journey.miniska
	# The screens (game.screen)
	${GAME_ROOT_DIR}/Data/Ui/ui.miniska
	${GAME_ROOT_DIR}/Data/Ui/pc.miniska
	# The pieces over the map and the battles (ScreenOverlay)
	${GAME_ROOT_DIR}/Data/Ui/hud/zone.miniska
	${GAME_ROOT_DIR}/Data/Ui/hud/notice.miniska
	${GAME_ROOT_DIR}/Data/Ui/hud/cards.miniska
	${GAME_ROOT_DIR}/Data/Ui/hud/prompt.miniska
	${GAME_ROOT_DIR}/Data/Ui/hud/dialog.miniska
	${GAME_ROOT_DIR}/Data/Ui/hud/battle.miniska
	${GAME_ROOT_DIR}/Data/Carnet/carnet.miniska
	# Called by the battles (BattleRules)
	${GAME_ROOT_DIR}/Data/Battle/rules.miniska
	${GAME_ROOT_DIR}/Data/Battle/ai.miniska
	${GAME_ROOT_DIR}/Data/Battle/habits.miniska
	${GAME_ROOT_DIR}/Data/Battle/reading.miniska
	${GAME_ROOT_DIR}/Data/Battle/switch.miniska
	${GAME_ROOT_DIR}/Data/Battle/dodge.miniska
	${GAME_ROOT_DIR}/Data/Battle/players.miniska
	${GAME_ROOT_DIR}/Data/Battle/status.miniska
	${GAME_ROOT_DIR}/Data/Battle/stages.miniska
	${GAME_ROOT_DIR}/Data/Battle/encounters.miniska
	${GAME_ROOT_DIR}/Data/Battle/skills.miniska
	${GAME_ROOT_DIR}/Data/Battle/rewards.miniska
	${GAME_ROOT_DIR}/Data/Battle/lines.miniska
	${GAME_ROOT_DIR}/Data/Battle/bond.miniska
	${GAME_ROOT_DIR}/Data/Battle/clash.miniska
	${GAME_ROOT_DIR}/Data/Battle/dash.miniska
	${GAME_ROOT_DIR}/Data/Battle/texts.miniska
	${GAME_ROOT_DIR}/Data/Items/items.miniska
	${GAME_ROOT_DIR}/Data/Battle/backdrop.miniska
	${GAME_ROOT_DIR}/Data/World/brush.miniska)
# The rules of the puzzles of the rooms (Levels/puzzles/<name>.miniska, pure : imported by their room, Levels/puzzles/play/<name>.miniska, and
# by the tools) and what their rooms share : modules
file(GLOB PUZZLE_RULES CONFIGURE_DEPENDS ${GAME_ROOT_DIR}/Levels/puzzles/*.miniska)
# (The rules of the Etudes : modules read by the generator, World/Borders/Etudes)
file(GLOB ETUDE_RULES CONFIGURE_DEPENDS ${GAME_ROOT_DIR}/Data/World/etudes/*.miniska ${GAME_ROOT_DIR}/Data/World/etudes.miniska)
# (The lands, each its file, gathered into Data/World/lands.miniska by the game : World/Hooks/ScriptHooks GatheredLands)
file(GLOB LAND_FILES CONFIGURE_DEPENDS ${GAME_ROOT_DIR}/Data/World/lands/*.miniska)
# (The base's hooks of the regions : modules asked by the generator, World/Hooks/ScriptHooks)
file(GLOB REGION_HOOKS CONFIGURE_DEPENDS ${GAME_ROOT_DIR}/Data/World/regions/*.miniska)
# The plans of the cities and of the villages (Data/World/cities, Data/World/villages : plan(...), the verbs of world.city and world.village)
file(GLOB CITY_PLANS CONFIGURE_DEPENDS ${GAME_ROOT_DIR}/Data/World/cities/*.miniska ${GAME_ROOT_DIR}/Data/World/villages/*.miniska)
list(APPEND GAME_SCRIPT_MODULES ${PUZZLE_RULES} ${ETUDE_RULES} ${LAND_FILES} ${REGION_HOOKS} ${CITY_PLANS} ${GAME_ROOT_DIR}/Data/World/beyond.miniska ${GAME_ROOT_DIR}/Levels/puzzles/play/room.miniska)
file(GLOB_RECURSE GAME_SCRIPTS CONFIGURE_DEPENDS ${GAME_ROOT_DIR}/Levels/*.miniska ${GAME_ROOT_DIR}/Resources/*.miniska)
# The agent scripts (run by tools/ska-console : tools/agent of the game and of the engine)
file(GLOB AGENT_SCRIPTS CONFIGURE_DEPENDS ${GAME_ROOT_DIR}/tools/agent/*.miniska ${GAME_ROOT_DIR}/external/ska/tools/agent/*.miniska)
list(APPEND GAME_SCRIPTS ${AGENT_SCRIPTS})
# The steps of the battles : a script started by the battle (BattleDirectorSystem)
list(APPEND GAME_SCRIPTS ${GAME_ROOT_DIR}/Data/Battle/steps.miniska)
# The arrivals of the wild chromis flying in or out of a hideout : a script started by the spawner (WorldState)
list(APPEND GAME_SCRIPTS ${GAME_ROOT_DIR}/Data/Battle/arrivals.miniska)
# The turns as in the classic battles : started by ClashSystem
list(APPEND GAME_SCRIPTS ${GAME_ROOT_DIR}/Data/Battle/turn.miniska)
# The menu of the trainer : started by its cards (MapCards)
list(APPEND GAME_SCRIPTS ${GAME_ROOT_DIR}/Data/Ui/menu.miniska)
list(REMOVE_ITEM GAME_SCRIPTS ${GAME_SCRIPT_MODULES})
skalang_check_scripts(smash_and_dash_scripts_check
	SCRIPTS ${GAME_SCRIPTS}
	MODULES ${GAME_SCRIPT_MODULES}
	BIND_DIRECTORIES ${SKA_SCRIPT_TEMPLATES_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/scripts
	WORKING_DIRECTORY ${GAME_ROOT_DIR})
# The scripts of the packs (the modules they replace, packs/<pack>/Data/Types/chart.miniska... ; their own, Levels/peaks/<kind>.miniska...) :
# each pack's read as the game reads them, the packs that come with the game laid over the base up to it (Data/Packs/base.ini packs=), a
# pack of its own over all of them (skalang_check --layer : its "wd:" imports from the top pack that has the file)
file(STRINGS ${GAME_ROOT_DIR}/Data/Packs/base.ini SAD_CHECK_BUILTIN_LINE REGEX "^packs=")
string(REGEX REPLACE "^packs=" "" SAD_CHECK_BUILTIN "${SAD_CHECK_BUILTIN_LINE}")
string(REPLACE "," ";" SAD_CHECK_BUILTIN "${SAD_CHECK_BUILTIN}")
set(SAD_CHECK_LAYERS "")
set(SAD_CHECK_BUILTIN_DIRS "")
foreach(pack IN LISTS SAD_CHECK_BUILTIN)
	string(STRIP "${pack}" pack)
	if(pack)
		list(APPEND SAD_CHECK_BUILTIN_DIRS ${GAME_ROOT_DIR}/${pack})
	endif()
endforeach()
file(GLOB SAD_CHECK_PACK_DIRS LIST_DIRECTORIES true ${GAME_ROOT_DIR}/packs/*)
_skalang_bind_arguments(SAD_CHECK_BIND SAD_CHECK_TEMPLATES ${SKA_SCRIPT_TEMPLATES_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/scripts)
set(SAD_CHECK_STAMPS "")
foreach(pack_dir IN LISTS SAD_CHECK_BUILTIN_DIRS SAD_CHECK_PACK_DIRS)
	get_filename_component(pack_name ${pack_dir} NAME)
	if(NOT IS_DIRECTORY ${pack_dir} OR pack_name IN_LIST SAD_CHECKED_PACKS)
		continue()
	endif()
	list(APPEND SAD_CHECKED_PACKS ${pack_name})
	# (Its layers : the packs that come with the game under it, all of them under a pack of its own)
	set(layers "")
	foreach(under IN LISTS SAD_CHECK_BUILTIN_DIRS)
		list(APPEND layers --layer ${under})
		if(under STREQUAL pack_dir)
			break()
		endif()
	endforeach()
	if(NOT pack_dir IN_LIST SAD_CHECK_BUILTIN_DIRS)
		list(APPEND layers --layer ${pack_dir})
	endif()
	file(GLOB_RECURSE scripts CONFIGURE_DEPENDS ${pack_dir}/*.miniska)
	if(NOT scripts)
		continue()
	endif()
	set(arguments "")
	foreach(script IN LISTS scripts)
		list(APPEND arguments --module ${script})
	endforeach()
	set(stamp ${CMAKE_CURRENT_BINARY_DIR}/smash_and_dash_scripts_check_${pack_name}.stamp)
	add_custom_command(OUTPUT ${stamp}
		COMMAND $<TARGET_FILE:skalang_check> ${SAD_CHECK_BIND} --wd ${GAME_ROOT_DIR} ${layers} ${arguments}
		COMMAND ${CMAKE_COMMAND} -E touch ${stamp}
		DEPENDS skalang_check ${scripts} ${SAD_CHECK_TEMPLATES} ${GAME_SCRIPTS} ${GAME_SCRIPT_MODULES}
		COMMENT "Checking the skalang scripts of the pack ${pack_name}"
		VERBATIM)
	list(APPEND SAD_CHECK_STAMPS ${stamp})
endforeach()
add_custom_target(smash_and_dash_pack_scripts_check ALL DEPENDS ${SAD_CHECK_STAMPS})

# The world generator (World/Generation : plain C++, no engine) against its golden files (tests/worldgen/golden.txt and
# infinite.txt, written again by "sad_worldgen_test --write")
find_package(Threads REQUIRED)
# (the villages and the cities are planned by their scripts : the VM of the hooks)
add_executable(sad_worldgen_test ${GAME_ROOT_DIR}/tests/worldgen/WorldgenTest.cpp ${GAME_ROOT_DIR}/tests/worldgen/Goldens.cpp ${CMAKE_CURRENT_SOURCE_DIR}/src/Game/Packs/Packs.cpp ${CMAKE_CURRENT_SOURCE_DIR}/src/Game/Gameplay/World/Hooks/ScriptHooks.cpp $<TARGET_OBJECTS:smash_and_dash_worldgen>)
target_include_directories(sad_worldgen_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src ${GAME_ROOT_DIR}/external/ska/external/doctest)
target_link_libraries(sad_worldgen_test skalang_std skalang_bytecode_interpreter skalang_bytecode_generator skalang skalog skabase Threads::Threads)
# (its own sources too : they draw and write whole regions through inline code of the engine and the generator)
if(NOT MSVC)
	target_compile_options(sad_worldgen_test PRIVATE $<$<CONFIG:Debug>:-O2>)
endif()
add_test(NAME sad_worldgen COMMAND sad_worldgen_test WORKING_DIRECTORY ${GAME_ROOT_DIR})

# The pure C++ of the chunks of the world (World/Chunks)
add_executable(sad_chunks_test ${GAME_ROOT_DIR}/tests/chunks/ChunksTest.cpp ${GAME_ROOT_DIR}/tests/chunks/SeasonTest.cpp ${GAME_ROOT_DIR}/tests/chunks/PaintedTest.cpp ${GAME_ROOT_DIR}/tests/chunks/StormTest.cpp ${GAME_ROOT_DIR}/tests/chunks/RoofTest.cpp ${GAME_ROOT_DIR}/tests/chunks/JourneyTest.cpp ${GAME_ROOT_DIR}/tests/chunks/EnduranceTest.cpp ${GAME_ROOT_DIR}/tests/chunks/FishingTest.cpp ${GAME_ROOT_DIR}/tests/chunks/AmbienceTest.cpp $<TARGET_OBJECTS:smash_and_dash_worldgen>)
target_include_directories(sad_chunks_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src ${GAME_ROOT_DIR}/external/ska/external/doctest)
find_package(Threads REQUIRED)
target_link_libraries(sad_chunks_test Threads::Threads)
add_test(NAME sad_chunks COMMAND sad_chunks_test WORKING_DIRECTORY ${GAME_ROOT_DIR})

# The files read through ska::Assets (skabase Base/IO/Assets.h : a folder, the package of an Android app)
add_executable(sad_assets_test ${GAME_ROOT_DIR}/tests/assets/AssetsTest.cpp ${CMAKE_CURRENT_SOURCE_DIR}/src/Game/Packs/Packs.cpp)
target_include_directories(sad_assets_test PRIVATE ${GAME_ROOT_DIR}/external/ska/external/doctest ${CMAKE_CURRENT_SOURCE_DIR}/src/Game)
target_compile_features(sad_assets_test PRIVATE cxx_std_17)
add_test(NAME sad_assets COMMAND sad_assets_test)

# The names of an old save read with the keys of its lands (Gameplay/Data/LandNames.h, plain C++)
add_executable(sad_land_names_test ${GAME_ROOT_DIR}/tests/lands/LandNamesTest.cpp)
target_include_directories(sad_land_names_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src/Game/Gameplay)
target_compile_features(sad_land_names_test PRIVATE cxx_std_17)
add_test(NAME sad_land_names COMMAND sad_land_names_test)

# The plans of the dungeons (World/Dungeon, plain C++)
# (the lands read from their data as the game reads them, the packs that come with the game laid : Packs, World/Hooks/ScriptHooks)
add_executable(sad_dungeon_test ${GAME_ROOT_DIR}/tests/dungeon/LayoutTest.cpp ${CMAKE_CURRENT_SOURCE_DIR}/src/Game/Packs/Packs.cpp ${CMAKE_CURRENT_SOURCE_DIR}/src/Game/Gameplay/World/Hooks/ScriptHooks.cpp $<TARGET_OBJECTS:smash_and_dash_worldgen>)
target_compile_definitions(sad_dungeon_test PRIVATE SAD_DUNGEONS="${GAME_ROOT_DIR}/Data/Dungeons")
target_include_directories(sad_dungeon_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src/Game/Gameplay/World ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_compile_features(sad_dungeon_test PRIVATE cxx_std_17)
target_link_libraries(sad_dungeon_test skalang_std skalang_bytecode_interpreter skalang_bytecode_generator skalang skalog skabase Threads::Threads)
# (its sources, the plans and the floors of thousands of seeds : optimised in Debug too, as sad_worldgen_test)
if(NOT MSVC)
	target_compile_options(sad_dungeon_test PRIVATE $<$<CONFIG:Debug>:-O2>)
endif()
# (from the repository root : the factions, Data/World/factions, read through ska::Assets)
add_test(NAME sad_dungeon COMMAND sad_dungeon_test WORKING_DIRECTORY ${GAME_ROOT_DIR})

# tools/dungeon-put : a dungeon written in the world of a run
if(NOT EMSCRIPTEN)
	add_executable(sad_dungeon_put ${GAME_ROOT_DIR}/tests/dungeon/PutDungeon.cpp ${CMAKE_CURRENT_SOURCE_DIR}/src/Game/Packs/Packs.cpp ${CMAKE_CURRENT_SOURCE_DIR}/src/Game/Gameplay/World/Hooks/ScriptHooks.cpp $<TARGET_OBJECTS:smash_and_dash_worldgen>)
	target_include_directories(sad_dungeon_put PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
	target_compile_features(sad_dungeon_put PRIVATE cxx_std_17)
	target_link_libraries(sad_dungeon_put skalang_std skalang_bytecode_interpreter skalang_bytecode_generator skalang skalog skabase Threads::Threads)
	target_compile_definitions(sad_dungeon_put PRIVATE SAD_DUNGEONS="${GAME_ROOT_DIR}/Data/Dungeons")
	# tools/tile-room : the map of every tile of the generator, written in the world of a run
	add_executable(sad_tile_room ${GAME_ROOT_DIR}/tests/worldgen/TileRoom.cpp $<TARGET_OBJECTS:smash_and_dash_worldgen>)
	target_include_directories(sad_tile_room PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
	target_compile_features(sad_tile_room PRIVATE cxx_std_17)
	target_link_libraries(sad_tile_room Threads::Threads)
	add_test(NAME sad_tile_room COMMAND sad_tile_room WORKING_DIRECTORY ${GAME_ROOT_DIR})
	# tools/roof-view : what is seen from the roof of a tower
	# tools/dungeon-sites : the entrances of the dungeons of a world
	add_executable(sad_dungeon_sites ${GAME_ROOT_DIR}/tests/dungeon/Sites.cpp ${CMAKE_CURRENT_SOURCE_DIR}/src/Game/Packs/Packs.cpp ${CMAKE_CURRENT_SOURCE_DIR}/src/Game/Gameplay/World/Hooks/ScriptHooks.cpp $<TARGET_OBJECTS:smash_and_dash_worldgen>)
	target_include_directories(sad_dungeon_sites PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
	target_compile_features(sad_dungeon_sites PRIVATE cxx_std_17)
	target_link_libraries(sad_dungeon_sites skalang_std skalang_bytecode_interpreter skalang_bytecode_generator skalang skalog skabase Threads::Threads)
	target_compile_definitions(sad_dungeon_sites PRIVATE SAD_DUNGEONS="${GAME_ROOT_DIR}/Data/Dungeons")

	# tools/border-lab : the borders of the painted world (World/Borders), without the game
	add_executable(sad_border_lab ${GAME_ROOT_DIR}/tests/borders/BorderLab.cpp ${CMAKE_CURRENT_SOURCE_DIR}/src/Game/Packs/Packs.cpp ${CMAKE_CURRENT_SOURCE_DIR}/src/Game/Gameplay/World/Hooks/ScriptHooks.cpp $<TARGET_OBJECTS:smash_and_dash_worldgen>)
	target_include_directories(sad_border_lab PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
	target_compile_features(sad_border_lab PRIVATE cxx_std_17)
	target_link_libraries(sad_border_lab skalang_std skalang_bytecode_interpreter skalang_bytecode_generator skalang skalog skabase Threads::Threads)
	add_test(NAME sad_borders COMMAND sad_border_lab test 1 24 WORKING_DIRECTORY ${GAME_ROOT_DIR})
	# (Every world has its lands : none refused, borders::Fit ; seeds 8 and 13 were, their start too near the sea)
	set_tests_properties(sad_borders PROPERTIES PASS_REGULAR_EXPRESSION "accepted 24 .*refused 0 ; leaks 0, unreached 0")
	# Data/World/lands.miniska : the base's lands gathered from their files (tools/border-lab lands --write)
	add_test(NAME sad_lands COMMAND sad_border_lab lands --check WORKING_DIRECTORY ${GAME_ROOT_DIR})
	# (A save keeps the numbers of its lands : a pack that lists its land first numbers it after them, SaveSlots::UseLands)
	add_test(NAME sad_lands_order COMMAND sad_border_lab order pinceaux racines forges marees WORKING_DIRECTORY ${GAME_ROOT_DIR})
	set_tests_properties(sad_lands_order PROPERTIES ENVIRONMENT "SAD_PACKS=tests/packs/first5")
	# A save of the base played with a pack of a fifth land : that land in an outer ring, nothing of before moved (Borders::growRings)
	add_test(NAME sad_rings_lands5 COMMAND sad_border_lab rings 1 6 pinceaux,racines,forges,marees racines,forges,pinceaux marees:racines WORKING_DIRECTORY ${GAME_ROOT_DIR})
	set_tests_properties(sad_rings_lands5 PROPERTIES ENVIRONMENT "SAD_PACKS=tests/packs/lands5")
	# Other layouts (tests/packs/ring4 : the four lands in a ring, the second ring of Etudes ; isle5 : five lands, the Brumes an island out in the
	# Beyond) : no leak, each land reached, an island across its moat frozen and at its ford dried, by nothing else
	add_test(NAME sad_borders_ring4 COMMAND sad_border_lab check 1 10 WORKING_DIRECTORY ${GAME_ROOT_DIR})
	set_tests_properties(sad_borders_ring4 PROPERTIES ENVIRONMENT "SAD_PACKS=tests/packs/ring4" PASS_REGULAR_EXPRESSION "accepted [1-9][0-9]* .*leaks 0, unreached 0")
	# (novalley : no valley, the start in the Racines, their disc ; their tint held from the start)
	add_test(NAME sad_borders_novalley COMMAND sad_border_lab check 1 8 WORKING_DIRECTORY ${GAME_ROOT_DIR})
	set_tests_properties(sad_borders_novalley PROPERTIES ENVIRONMENT "SAD_PACKS=tests/packs/novalley" PASS_REGULAR_EXPRESSION "accepted [1-9][0-9]* .*leaks 0, unreached 0")
	add_test(NAME sad_borders_isle5 COMMAND sad_border_lab check 1 10 WORKING_DIRECTORY ${GAME_ROOT_DIR})
	set_tests_properties(sad_borders_isle5 PROPERTIES ENVIRONMENT "SAD_PACKS=tests/packs/isle5" PASS_REGULAR_EXPRESSION "accepted [1-9][0-9]* .*leaks 0, unreached 0")
	# The Tomes : a world of four lands of the five installed, picked by its seed (tests/packs/pick5 : the Brumes, with the Racines whose faction
	# they borrow), each pick laid as the game lays the world of a save (packs::UseWorld) : its worlds good, every land of them reached
	# (Seeds 2 to 5 : the four picks of tests/packs/pick5, each without another land)
	add_test(NAME sad_borders_pick5 COMMAND sad_border_lab check 2 5 WORKING_DIRECTORY ${GAME_ROOT_DIR})
	set_tests_properties(sad_borders_pick5 PROPERTIES ENVIRONMENT "SAD_PACKS=tests/packs/pick5" PASS_REGULAR_EXPRESSION "the worlds without"
		FAIL_REGULAR_EXPRESSION "refused [1-9]|leaks [1-9]|unreached [1-9]|no file|LIKE :")
	# The puzzle of each Etude (closed as found, crossed by its seasons and its lever, open once done), 8 worlds : about 30 s
	add_test(NAME sad_etudes COMMAND sad_border_lab etudes 1 8 WORKING_DIRECTORY ${GAME_ROOT_DIR})
	# tools/frozen-lab : the regions a save has written stay as they are, whatever packs come after them (the design "lands as packs")
	add_executable(sad_frozen_lab ${GAME_ROOT_DIR}/tests/worldgen/FrozenLab.cpp ${CMAKE_CURRENT_SOURCE_DIR}/src/Game/Packs/Packs.cpp ${CMAKE_CURRENT_SOURCE_DIR}/src/Game/Gameplay/World/Hooks/ScriptHooks.cpp $<TARGET_OBJECTS:smash_and_dash_worldgen>)
	target_include_directories(sad_frozen_lab PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
	target_compile_features(sad_frozen_lab PRIVATE cxx_std_17)
	target_link_libraries(sad_frozen_lab skalang_std skalang_bytecode_interpreter skalang_bytecode_generator skalang skalog skabase Threads::Threads)
	# The base after the base : a region written, walked on, written again from the save's plan : not a file moves (about 30 s)
	add_test(NAME sad_frozen COMMAND ${GAME_ROOT_DIR}/tools/frozen-lab --name ctest WORKING_DIRECTORY ${GAME_ROOT_DIR})
	# The same save walked on with a pack of a fifth land : its land in an outer ring, the regions written before the same
	add_test(NAME sad_frozen_lands5 COMMAND ${GAME_ROOT_DIR}/tools/frozen-lab --name ctest_lands5 --after tests/packs/lands5 WORKING_DIRECTORY ${GAME_ROOT_DIR})
	# A save written with that pack, walked on without it : its files kept, its land blank from now (borders::IsBlank)
	add_test(NAME sad_frozen_gone5 COMMAND ${GAME_ROOT_DIR}/tools/frozen-lab --name ctest_gone5 --before tests/packs/lands5 --kept WORKING_DIRECTORY ${GAME_ROOT_DIR})
	# tools/biome-lab : the biomes as data (Data/World/biomes.ini), without the game ; a pack's biome checked over the base
	add_executable(sad_biome_lab ${GAME_ROOT_DIR}/tests/worldgen/BiomeLab.cpp ${CMAKE_CURRENT_SOURCE_DIR}/src/Game/Packs/Packs.cpp ${CMAKE_CURRENT_SOURCE_DIR}/src/Game/Gameplay/World/Hooks/ScriptHooks.cpp $<TARGET_OBJECTS:smash_and_dash_worldgen>)
	target_include_directories(sad_biome_lab PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
	target_compile_features(sad_biome_lab PRIVATE cxx_std_17)
	target_link_libraries(sad_biome_lab skalang_std skalang_bytecode_interpreter skalang_bytecode_generator skalang skalog skabase Threads::Threads)
	add_test(NAME sad_biomes COMMAND sad_biome_lab test WORKING_DIRECTORY ${GAME_ROOT_DIR})
	# The cities : save1's capital of the Marées planned by its script (packs/marees/Data/World/cities/marees.miniska), its plan as it must be (CheckCity)
	add_test(NAME sad_cities COMMAND sad_biome_lab city 7 WORKING_DIRECTORY ${GAME_ROOT_DIR})
	add_executable(sad_route_lab ${GAME_ROOT_DIR}/tests/route/RouteLab.cpp ${CMAKE_CURRENT_SOURCE_DIR}/src/Game/Packs/Packs.cpp ${CMAKE_CURRENT_SOURCE_DIR}/src/Game/Gameplay/World/Hooks/ScriptHooks.cpp $<TARGET_OBJECTS:smash_and_dash_worldgen>)
	target_include_directories(sad_route_lab PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
	target_compile_features(sad_route_lab PRIVATE cxx_std_17)
	target_link_libraries(sad_route_lab skalang_std skalang_bytecode_interpreter skalang_bytecode_generator skalang skalog skabase Threads::Threads)
	target_compile_definitions(sad_route_lab PRIVATE SAD_RESOURCES="${GAME_ROOT_DIR}/Resources" SAD_DUNGEONS="${GAME_ROOT_DIR}/Data/Dungeons")
	add_test(NAME sad_route COMMAND sad_route_lab test 1 24 WORKING_DIRECTORY ${GAME_ROOT_DIR})
	# Each small dungeon placed has its site (save1's world : its regions planned as the game writes them, 20 s)
	add_test(NAME sad_route_sites COMMAND sad_route_lab sites 7 7 WORKING_DIRECTORY ${GAME_ROOT_DIR})
	# The ring of each peak closed (no way in on foot, nor by a climb, until its stream opens it : SCRIPTING.md "The peaks"), its inside walked
	add_test(NAME sad_peak_rings COMMAND sad_route_lab rings 1 8 WORKING_DIRECTORY ${GAME_ROOT_DIR})
	# (Their kinds are the packs' : the packs that come with the game laid, as the game lays them)
	set_tests_properties(sad_peak_rings PROPERTIES ENVIRONMENT "SAD_PACKS=" PASS_REGULAR_EXPRESSION "world 1 : [^\n]*ring [1-9]"
		FAIL_REGULAR_EXPRESSION "LEAK|NOT REACHED|NOT ON ITS STREAM")
	# Without a valley (tests/packs/novalley : the trainer wakes in the Racines, their disc around the start) : every world can be finished
	add_test(NAME sad_route_novalley COMMAND sad_route_lab test 1 8 WORKING_DIRECTORY ${GAME_ROOT_DIR})
	set_tests_properties(sad_route_novalley PROPERTIES ENVIRONMENT "SAD_PACKS=tests/packs/novalley")
	# The valley alone, no faction (tests/packs/valleyonly : a sandbox, its edge open into the Beyond) ; a land alone around it, two
	# (racines1, racines2 : the abilities of the factions not there, the pack's to give)
	# (moat4 : the Marees in the ring with a moat, EDGE "moat" : its water in place of the paper of its lines, its fords ; reached across it
	# frozen or at a ford dried, never into the Beyond ; its canvas the tint of the next land around ; thicket4 : its moat a thicket, a kind
	# of moat, Data/World/moats)
	foreach(pack valleyonly racines1 racines2 moat4 thicket4)
		add_test(NAME sad_borders_${pack} COMMAND sad_border_lab check 1 8 WORKING_DIRECTORY ${GAME_ROOT_DIR})
		set_tests_properties(sad_borders_${pack} PROPERTIES ENVIRONMENT "SAD_PACKS=tests/packs/${pack}" PASS_REGULAR_EXPRESSION "accepted [1-9][0-9]* .*leaks 0, unreached 0")
		add_test(NAME sad_route_${pack} COMMAND sad_route_lab test 1 8 WORKING_DIRECTORY ${GAME_ROOT_DIR})
		set_tests_properties(sad_route_${pack} PROPERTIES ENVIRONMENT "SAD_PACKS=tests/packs/${pack}")
	endforeach()

	# tools/case cave : a room of ghosts written in the world of a run
	add_executable(sad_cave_put ${GAME_ROOT_DIR}/tests/dungeon/PutCave.cpp $<TARGET_OBJECTS:smash_and_dash_worldgen>)
	target_include_directories(sad_cave_put PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
	target_compile_features(sad_cave_put PRIVATE cxx_std_17)
	target_link_libraries(sad_cave_put Threads::Threads)
	target_compile_definitions(sad_cave_put PRIVATE SAD_DUNGEONS="${GAME_ROOT_DIR}/Data/Dungeons")

	# tools/ghost-lab : the rooms of the haunted cave (World/Dungeon/Ghosts), without the game
	add_executable(sad_ghost_lab ${GAME_ROOT_DIR}/tests/dungeon/GhostLab.cpp ${CMAKE_CURRENT_SOURCE_DIR}/src/Game/Gameplay/World/Dungeon/Ghosts.cpp)
	target_include_directories(sad_ghost_lab PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
	target_compile_features(sad_ghost_lab PRIVATE cxx_std_17)
	# (it searches every room : optimised in Debug too, as sad_worldgen_test)
	if(NOT MSVC)
		target_compile_options(sad_ghost_lab PRIVATE $<$<CONFIG:Debug>:-O2>)
	endif()
	add_test(NAME sad_ghosts COMMAND sad_ghost_lab test 1 12 2)
	add_executable(sad_lake_put ${GAME_ROOT_DIR}/tests/dungeon/PutLake.cpp $<TARGET_OBJECTS:smash_and_dash_worldgen>)
	target_include_directories(sad_lake_put PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
	target_compile_features(sad_lake_put PRIVATE cxx_std_17)
	target_link_libraries(sad_lake_put Threads::Threads)
	target_compile_definitions(sad_lake_put PRIVATE SAD_DUNGEONS="${GAME_ROOT_DIR}/Data/Dungeons")
	add_executable(sad_lake_lab ${GAME_ROOT_DIR}/tests/dungeon/LakeLab.cpp ${CMAKE_CURRENT_SOURCE_DIR}/src/Game/Gameplay/World/Dungeon/Lake.cpp)
	target_include_directories(sad_lake_lab PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
	target_compile_features(sad_lake_lab PRIVATE cxx_std_17)
	add_test(NAME sad_lake COMMAND sad_lake_lab test 1 200)

	add_executable(sad_roof_view ${GAME_ROOT_DIR}/tests/dungeon/RoofView.cpp $<TARGET_OBJECTS:smash_and_dash_worldgen>)
	target_include_directories(sad_roof_view PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
	target_compile_features(sad_roof_view PRIVATE cxx_std_17)
	target_link_libraries(sad_roof_view Threads::Threads)
	# The labs that build whole worlds (their own sources too, the bindings of the scripts of ScriptHooks.cpp : optimised in Debug,
	# as sad_worldgen_test and the script VM, the root CMakeLists.txt ; the Debug CI runs them within its timeouts)
	if(NOT MSVC)
		foreach(lab sad_dungeon_put sad_dungeon_sites sad_border_lab sad_frozen_lab sad_biome_lab sad_route_lab)
			target_compile_options(${lab} PRIVATE $<$<CONFIG:Debug>:-O2>)
		endforeach()
	endif()
endif()

# The screens of the scripts (the engine's model of them, plain C++ : ska_draw Graphic/Ui/ScreenModel, Palette)
set(SKA_UI_DIR ${GAME_ROOT_DIR}/external/ska/ska_draw/src/src/Graphic/Ui)
add_executable(sad_screen_test ${GAME_ROOT_DIR}/tests/screen/ScreenModelTest.cpp ${SKA_UI_DIR}/ScreenModel.cpp ${SKA_UI_DIR}/Palette.cpp)
target_include_directories(sad_screen_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src ${GAME_ROOT_DIR}/external/ska/external/doctest)
target_compile_features(sad_screen_test PRIVATE cxx_std_17)
add_test(NAME sad_screen COMMAND sad_screen_test)
# The interface takes its colours from the theme (Data/Ui/theme.ini)
find_package(Python3 COMPONENTS Interpreter)
if(Python3_FOUND)
	add_test(NAME sad_theme COMMAND Python3::Interpreter ${GAME_ROOT_DIR}/tools/ui-theme ${GAME_ROOT_DIR})
	# The plans of the Croquis (World/Dungeon/Croquis.cpp) : each one a way, a dead end at least
	add_test(NAME sad_croquis COMMAND Python3::Interpreter ${GAME_ROOT_DIR}/tools/croquis/solve.py)
	# The files read through ska::Assets, never a std::ifstream (the package of an Android app : skabase Base/IO/Assets.h)
	add_test(NAME sad_assets_seam COMMAND Python3::Interpreter ${GAME_ROOT_DIR}/tests/assets_seam.py)
	# The public base holds nothing of the Kanto pack : each binary file has its provenance (ASSETS.txt), no denied word (tests/clean_base.py)
	add_test(NAME sad_clean COMMAND Python3::Interpreter ${GAME_ROOT_DIR}/tests/clean_base.py)
	# The effects of the skills : only what the battle knows (Data/Skills, [Effects])
	# The roles of the species name species the game has (Data/Roster/roles.miniska : tests/roles_check.py)
	add_test(NAME sad_roles COMMAND Python3::Interpreter ${GAME_ROOT_DIR}/tests/roles_check.py)
	add_test(NAME sad_skills COMMAND Python3::Interpreter ${GAME_ROOT_DIR}/tests/skills_data.py)
	# The packs hold together : their species' skills, their pictures, their words, what they require (tests/packs_check.py)
	# The base factions the fake Map.faction of the script tests knows are those of the files (tests/fakes/factions.py)
	add_test(NAME sad_factions_fake COMMAND Python3::Interpreter ${GAME_ROOT_DIR}/tests/fakes/factions.py)
	add_test(NAME sad_packs COMMAND Python3::Interpreter ${GAME_ROOT_DIR}/tests/packs_check.py)
	# The puzzles of the rooms of every pack (packs/*, tests/packs/*) solved without the game, their rooms compiled over their layers
	add_test(NAME sad_pack_puzzles COMMAND Python3::Interpreter ${GAME_ROOT_DIR}/tests/pack_puzzles.py $<TARGET_FILE:skalang_check>
		${SKA_SCRIPT_TEMPLATES_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/scripts ${GAME_ROOT_DIR}/tests/fakes)
endif()

# The plain C++ of the game (the generator, its labs and tests, the web workers) reads its files through ska::Assets (skabase)
foreach(plain sad_assets_test sad_worldgen_test sad_chunks_test sad_dungeon_test sad_dungeon_put sad_tile_room sad_dungeon_sites sad_border_lab sad_biome_lab
		sad_route_lab sad_cave_put sad_ghost_lab sad_lake_put sad_lake_lab sad_roof_view sad_screen_test)
	if(TARGET ${plain})
		target_link_libraries(${plain} skabase)
	endif()
endforeach()

# Headless script tests (ctest, no window) : the scripts run with the templates of the engine and game functions (their
# default bodies), the fakes of tests/fakes (ex : an engine keeping the game variables), and the layer tests/layer (the lands gathered
# with the packs that come with the game)
file(GLOB GAME_SCRIPT_TESTS CONFIGURE_DEPENDS ${GAME_ROOT_DIR}/tests/*_test.miniska)
skalang_test_scripts(game_script
	TESTS ${GAME_SCRIPT_TESTS}
	BIND_DIRECTORIES ${SKA_SCRIPT_TEMPLATES_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/scripts ${GAME_ROOT_DIR}/tests/fakes
	WORKING_DIRECTORY ${GAME_ROOT_DIR}
	# (The data the game gathers with the packs that come with it : the lands, tests/layer/Data/World/lands.miniska, sad_lands)
	LAYERS ${GAME_ROOT_DIR}/tests/layer)
