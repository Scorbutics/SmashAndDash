#pragma once
#include <string>
#include <vector>
#include "Core/Point.h"
#include "Core/Rectangle.h"
#include "Core/ECS/ECSDefines.h"
#include "Chunks/EntityRecords.h"

class CustomEntityManager;
class WorldState;

// The entities of the chunks : taken with their chunk when it leaves (their records kept, <save>/Chunks.txt), brought
// back when it comes again. The wild chromis, the arrivals on their way, the characters of the maps.
class ChunkEntities {
public:
	ChunkEntities(CustomEntityManager& entityManager, WorldState& worldState);

	// The records of the save (the folder of the save)
	void load(const std::string& saveFolder);
	// The records, with the entities of the chunks loaded (their blocks in the world), to the save
	// (unmade : chunks loaded whose events of the loading have not run yet : not known in the save, they run when it is played again)
	void save(const std::string& saveFolder, const std::vector<std::pair<std::string, ska::Rectangle>>& loaded, const std::vector<std::string>& unmade = {}) const;

	// The chunk ran its loading events once (it has a record) : they do not run again
	bool known(const std::string& name) const { return m_store.chunks.count(name) != 0; }
	// The tools that write maps again under a game (tools/case) : the records of the maps whose name starts so are forgotten (their
	// loading events run again as they come)
	void forget(const std::string& prefix);
	// The records of a save put back (Save.restore : the tools) : the chunks loaded lose their entities and get those of the records again ;
	// a chunk the records do not know keeps its own (its loading events ran since)
	void restoreFrom(const std::string& saveFolder, const std::vector<std::pair<std::string, ska::Rectangle>>& loaded);
	// A chunk comes : its entities back (blocks : its blocks in the world)
	void arrive(const std::string& name, const ska::Rectangle& blocks);
	// A chunk leaves : its entities in its record, removed from the map
	void leave(const std::string& name, const ska::Rectangle& blocks);
	// A chunk left before its events of the loading ran (ska::TileWorld::chunkScriptsPending : loaded and gone at once, the trainer held) :
	// not known, its events run when it comes again (else what they place, the stones of a crossing, would never be there)
	void unmade(const std::string& name) { m_store.chunks.erase(name); }

	// The time played, which the records are dated with
	long long time() const { return m_store.time; }
	void tick(unsigned int ellapsedTime) { m_store.time += ellapsedTime; }

private:
	// The entities of the map standing in the blocks, with their records
	std::vector<std::pair<ska::EntityId, chunks::EntityRecord>> capture(const ska::Rectangle& blocks) const;
	chunks::ChunkRecord record(const std::vector<std::pair<ska::EntityId, chunks::EntityRecord>>& entities) const;
	void placeTraps(const std::string& name);
	void restore(const chunks::EntityRecord& record, ska::Point<int> block);

	CustomEntityManager& m_entityManager;
	WorldState& m_worldState;
	chunks::EntityStore m_store;
};
