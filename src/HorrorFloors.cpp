#include "stdafx.h"

// ===================================================================================================================
// (horror) EXTRA FLOORS: two more in the Cathedral, three more in the Catacombs, one more in the Caves
//
//   Cathedral   1  2  [122]  3  [123]  4                    shown as floors  1 ..  6
//   Catacombs   5  [124]  6  [125]  7  [126]  8                               7 .. 13
//   Caves       9  10  [119]  11  12                                         14 .. 18
//   Hell        13 14 15 16                                                   19 .. 22
//   Nest 17..20 and Crypt 21..24 keep their numbers inside the game and are shown as 23 .. 30.
//
// The game knows a floor by its number (DUNGEON), 1..24 for the main floors, and does arithmetic on it. The new floors have
// numbers of their own: 122..126 (the last five that fit, DungeonCount is now 127) and 119, a floor of the Dark Campaign
// (its mission 11), which that mode gets back when it is played. Everything else about the old floors stays: quests, set
// pieces and town entrances are where they were, and heroes saved before can walk into the new floors.
//
// A new floor is like the floor before it ("base floor": 122 -> 2, 123 -> 3, 124 -> 5, 125 -> 6, 126 -> 7, 119 -> 10): same
// area, same difficulty level (so the same monsters and items). It has none of the old floor's quests and named monsters (they
// would be on two floors), and two champion packs more instead; only the Butcher is moved to one (HorrorMoveEarlyQuests below).
// Wherever the game compared floor numbers as numbers, it asks the functions here (search for HorrorBaseFloor /
// HorrorIsExtraFloor).
//
// The stairs: CurDungeon's "Dungeon + 1" and "Dungeon - 1" walk the list above (BaseQuests.cpp). With HorrorExtraFloors off
// the new floors are skipped and the floors are numbered as before. All players of a network game need the same setting.
// ===================================================================================================================

static const int FloorChain[] = { 1, 2, 122, 3, 123, 4, 5, 124, 6, 125, 7, 126, 8, 9, 10, 119, 11, 12, 13, 14, 15, 16 };
enum { FLOORS_IN_CHAIN = countof( FloorChain ), MAIN_FLOORS_SHOWN = 30 };

static bool ExtraFloorsOn()
{
	return HorrorExtraFloors && GameMode != GM_DARK_CAMPAIGN;
}

// one of the new floors (also with the dial off: a hero may stand on one)
bool HorrorIsExtraFloor( int floor )
{
	return floor >= 122 && floor <= 126 || floor == DUN_119_DEEPER_CAVES && GameMode != GM_DARK_CAMPAIGN;
}

// the old floor a new floor is modelled on; every other floor is its own
DUNGEON HorrorBaseFloor( int floor )
{
	if( HorrorIsExtraFloor( floor ) ){
		switch( floor ){
		case 122:                   return DUN_2_CHURCH_2;
		case 123:                   return DUN_3_CHURCH_3;
		case 124:                   return DUN_5_CATACOMB_1;
		case 125:                   return DUN_6_CATACOMB_2;
		case 126:                   return DUN_7_CATACOMB_3;
		case DUN_119_DEEPER_CAVES:  return DUN_10_CAVE_2;
		}
	}
	return (DUNGEON) floor;
}

static int PlaceInChain( int floor )
{
	if( floor == DUN_119_DEEPER_CAVES && GameMode == GM_DARK_CAMPAIGN ) return -1;
	for( int i = 0; i < FLOORS_IN_CHAIN; ++i ) if( FloorChain[ i ] == floor ) return i;
	return -1;
}

// is this floor of the list part of the game being played
static bool FloorInUse( int floor )
{
	if( floor == DUN_119_DEEPER_CAVES && GameMode == GM_DARK_CAMPAIGN ) return false;	// there it is the mission's floor
	return ExtraFloorsOn() || !HorrorIsExtraFloor( floor );
}

// the floor one flight of stairs down (step 1) or up (step -1) from 'floor'
DUNGEON HorrorFloorStairs( int floor, int step )
{
	int i = PlaceInChain( floor );
	if( i >= 0 ){
		for( i += step; i >= 0 && i < FLOORS_IN_CHAIN; i += step ){
			if( FloorInUse( FloorChain[ i ] ) ) return (DUNGEON) FloorChain[ i ];
		}
		return step > 0 ? DUN_17_ABYSS_1 : DUN_0_TOWN;
	}
	floor += step;
	if( floor >= DungeonCount ) floor = DUN_0_TOWN;
	if( floor < DUN_0_TOWN ) floor = DungeonCount - 1;
	return (DUNGEON) floor;
}

// ---------------------------------------------------------------------------------------------- no early bosses
// HorrorNoEarlyBosses: no named boss on the first floor of an area (Cathedral, Catacombs, Caves, Hell, Nest, Crypt), and the
// Butcher not before the third cathedral floor. Random named monsters are simply left out there (Monster.cpp LoadBossesOnLevel);
// the quests that would bring a boss to such a floor are moved. Champions are not bosses and stay. The Dark Campaign, whose
// missions are placed by hand, is left as it is.
bool HorrorIsFirstFloor( int floor )
{
	return HorrorNoEarlyBosses && GameMode != GM_DARK_CAMPAIGN
	    && is( floor, DUN_1_CHURCH_1, DUN_5_CATACOMB_1, DUN_9_CAVE_1, DUN_13_HELL_1, DUN_17_ABYSS_1, DUN_21_CRYPT_1 );
}

// Called when the quests of a new game have been set up (onlyUnvisited false), and after a saved game has been loaded (true: a
// floor the hero has been to stays as it was made).
void HorrorMoveEarlyQuests( bool onlyUnvisited )
{
	if( !HorrorNoEarlyBosses || GameMode == GM_DARK_CAMPAIGN ) return;
	const Player& me = Players[ CurrentPlayerIndex ];
	auto untouched = [&]( int floor ){ return !onlyUnvisited || !me.dungeonVisited[ floor ]; };
	auto move = [&]( Quest& quest, DUNGEON to ){
		if( untouched( quest.dungeonStart ) && untouched( to ) ) quest.dungeonStart = to;
	};

	// the Butcher: floor three of the cathedral as it is shown, which is a new floor when there are extra floors
	Quest& butcher = Quests[ Q_6_THE_BUTCHER ];
	if( is( butcher.dungeonStart, DUN_1_CHURCH_1, DUN_2_CHURCH_2 ) ) move( butcher, ExtraFloorsOn() ? DUN_122_CHURCH_2B : DUN_3_CHURCH_3 );

	// the Warlord of Blood goes one floor down, and the Cursed Blade, which needs that floor's room, comes up in exchange
	Quest& warlord = Quests[ Q_11_WARLORD_OF_BLOOD ];
	if( warlord.status != QS_0_NO && warlord.dungeonStart == DUN_13_HELL_1 && untouched( DUN_13_HELL_1 ) && untouched( DUN_14_HELL_2 ) ){
		warlord.dungeonStart = DUN_14_HELL_2;
		Quest& blade = Quests[ Q_21_THE_CURSED_BLADE ];
		if( blade.status != QS_0_NO && blade.dungeonStart == DUN_14_HELL_2 ) blade.dungeonStart = DUN_13_HELL_1;
	}

	// in network games the Skeleton King haunts the first floor of the crypt: the second instead
	Quest& leoric = Quests[ Q_12_THE_CURSE_OF_KING_LEORIC ];
	if( MaxCountOfPlayersInGame != 1 && leoric.dungeonStart == DUN_21_CRYPT_1 ) move( leoric, DUN_22_CRYPT_2 );
}

// the number a floor is shown with
// one of the last 'count' floors of its area, in the order they are walked; quest areas never are (where the music plays)
bool HorrorIsLateFloor( int floor, int count )
{
	const int base = ExtraFloorsOn() && HorrorIsExtraFloor( floor ) ? HorrorBaseFloor( floor ) : floor;
	if( base < 1 || base > 24 ) return false;
	const int lastOfArea = ( base - 1 ) / 4 * 4 + 4;
	return HorrorFloorNumber( floor ) > HorrorFloorNumber( lastOfArea ) - count;
}

int HorrorFloorNumber( int floor )
{
	if( (uint) floor >= (uint) DungeonCount ) return floor;
	if( ExtraFloorsOn() ){
		const int i = PlaceInChain( floor );
		if( i >= 0 ) return i + 1;
		if( floor >= 17 && floor <= 24 ) return floor + ( FLOORS_IN_CHAIN - 16 );
		if( floor == 0 ) return 0;
		const int level = Dungeons[ floor ].level;		// a quest floor: the number of the floor of its level
		return level >= 1 && level <= 24 ? HorrorFloorNumber( level ) : level;
	}
	return floor <= 24 ? floor : Dungeons[ floor ].level;
}

// Called when a level is loaded, once the game mode is known: the table rows that depend on it, the names of the floors,
// and a layout seed for a new floor in a game that was saved before there were new floors.
void HorrorApplyFloors()
{
	static char* oldName[ 25 ];
	static char* oldWarp[ 25 ];
	static char names[ DungeonCount ][ 24 ], warps[ DungeonCount ][ 24 ];
	static bool kept = false;
	if( !kept ){
		kept = true;
		for( int d = 1; d <= 24; ++d ){ oldName[ d ] = Dungeons[ d ].name; oldWarp[ d ] = Dungeons[ d ].warpName; }
	}

	BaseDungeon& cave = Dungeons[ DUN_119_DEEPER_CAVES ];
	if( GameMode == GM_DARK_CAMPAIGN ){
		cave.level = 11; cave.isQuest = true;  cave.name = "Deeper Caves"; cave.warpName = "the Deeper Caves";
	}else{
		cave.level = 10; cave.isQuest = false; cave.name = "Cave 3";       cave.warpName = "Level 16";
	}

	static const char* const areas[] = { "Town", "Church", "Catacomb", "Cave", "Hell" };
	for( int d = 1; d < DungeonCount; ++d ){
		const bool main = d <= 24;
		if( !main && !HorrorIsExtraFloor( d ) ) continue;
		if( !ExtraFloorsOn() ){
			if( main ){ Dungeons[ d ].name = oldName[ d ]; Dungeons[ d ].warpName = oldWarp[ d ]; continue; }
		}
		const int i = PlaceInChain( d );
		if( i >= 0 ){		// Cathedral to Hell: numbered through the area, "Level n" through all of them
			const int area = Dungeons[ d ].genType;
			int inArea = 1;
			for( int k = 0; k < i; ++k ) if( Dungeons[ FloorChain[ k ] ].genType == area ) ++inArea;
			sprintf( names[ d ], "%s %i", areas[ area ], inArea );
			Dungeons[ d ].name = names[ d ];
		}else if( main ){
			Dungeons[ d ].name = oldName[ d ];
		}
		sprintf( warps[ d ], "Level %i", HorrorFloorNumber( d ) );
		Dungeons[ d ].warpName = warps[ d ];
	}

	const int here = (DUNGEON) Dungeon;
	if( HorrorIsExtraFloor( here ) && !DungeonRandSeed[ here ] ){
		DungeonRandSeed[ here ] = (int)( (unsigned) DungeonRandSeed[ HorrorBaseFloor( here ) ] ^ ( (unsigned) here * 0x9E3779B1u ) ) & 0x7FFFFFFF;
	}
}
