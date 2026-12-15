#include "stdafx.h"
#include <map>
#include <vector>

// ===================================================================================================================
// (horror) DARK LEVELS, THE LANTERN, SIGHT, SHY AND WANDERING MONSTERS
//
// DARK LEVELS. In the church and the catacombs (and the crypt of Hellfire, which is built like them) you give off NO light of your
// own, not even at your feet (a light radius of -1: Lights.cpp DoLighting). What lights you is a lantern, a light radius bonus from
// items, perks and the like (the radius is then the bonus: +4 = 4), and whatever else shines. HorrorDarkGlow gives a small glow
// back if wanted. The caves (lava), hell, the nest and the town keep their light. Only the LIGHT you give off is turned down. The
// radius of your VISION is untouched, exactly like for the Thief (see CalcCharParams). Your own hero is drawn at most
// HorrorHeroDark dark (Draw.cpp DrawPlayer), so that you can still make out where you stand.
//
// THE LANTERN (base item BI_2896_LANTERN, its picture is HorrorLanternPic.h; held like a shield or in the free hand). A hero who enters a game
// without one gets one. Clicking a light source lights it (Object.cpp HorrorUseLightSource): a LARGE one (brazier, burning
// cross) gives HorrorLanternLargeMinutes and stays; a SMALL one (candles, torches, skull fire) gives
// HorrorLanternSmallMinutes and goes out. Light never adds up: the lantern is filled to what the source gives, and a source
// that would give no more than the lantern still has is left alone.
//   The light: HorrorLanternPercent % of the normal radius with the lantern in a hand, half of that when it is only carried
// (inventory, cursor, the other weapon set). The Thief gives off no light at all, as before. On the ground a lit lantern lights
// the spot with the held radius. It burns, carried or dropped, everywhere but in the town; 20 game ticks are a second.
//   THE TOWN is held dim (HorrorTownLight % of daylight, HorrorTownDim). Every lantern shines there, lit or not, and burns
// nothing: a new hero meets the lantern at once. The darkness and the lantern's light there are the shader's (HorrorWarm.hlsl);
// the game's own lighting does nothing in town.
//   A new hero starts with a full one (Item.cpp CreateInitialItems). Filling it sounds like catching fire (HorrorLanternSound),
// and a small meter above the panel shows what is left (HorrorLanternMeter).
//   The time left is kept in Item::amount (which only gold used), so it is saved and sent with the item; RecreateItem puts it back.
// Each computer burns the lanterns of its own hero and those that lie on the ground it sees. What the others need to know about a
// hero's lantern (in hand, carried or dark; seconds left) goes out as CMD_110_LANTERN whenever it changes. A level you leave
// remembers when: a lantern left burning there has burned that much longer when you come back (not across a save and load).
//
// SIGHT (HorrorFogOfWar). What is not in a straight line of sight from your hero is not drawn at all, explored or not: walls and
// closed doors hide what is behind them (shadow casting over the tiles that block sight). Walls that face an open tile you see are
// drawn. Infravision still shows monsters. Only your own hero's sight counts. Not in town.
//
// SEEING. Pointing at things, the Alt names and rings of items, and the targets of a game controller only work on what is in sight
// and lit (HorrorCanSee: the tile is at most HorrorSightLight dark). Infravision shows monsters anyway. Items and objects right
// next to you can be found by feel, and the Thief's eyes see them in any dark.
//
// SHY MONSTERS. While a player on the level has a lantern burning (and more than ten seconds of it are left), some of the weak
// monsters (zombies, melee skeletons, scavengers, melee goatmen, fallen ones; no bosses, no unique monsters, no summons, nothing
// that is hurt, nothing that is walking or fighting at that moment) HESITATE when they are HorrorShyNear .. HorrorShyRange tiles
// from the lantern bearer: they stand and watch (turned to the bearer) instead of closing in, and only creep a little closer in
// every third window of three seconds. Closer than HorrorShyNear they fight as usual, as they do as soon as they are hurt. Which
// monsters are shy is fixed by their number, HorrorShyPercent % of them are. Everything in here depends on the monster's slot, the
// lantern time and the player positions only, never on the random numbers of the game.
//
// WANDERERS. All monsters of a level exist from the start and sleep until they see a player. HorrorWanderers % of the ordinary ones
// (no bosses or their packs, no summons, no statues or invisible lurkers, none on quest levels) stroll about instead of standing:
// a few tiles one way, a rest, another way; never close to a stairway. HorrorDoorOpeners % of those can open doors, and keep the
// ability when they hunt.
//
// HUNTERS. So that nobody is safe by standing still: about every HorrorHuntSeconds one of the ordinary monsters that has not
// noticed anyone sets out for a hero on the level, one of the nearest by the way on foot. It walks there round the walls, opens
// doors, and does not shy from stairways; once it sees the hero its own AI takes over, and when it loses sight it goes on looking.
// Not in town or on quest levels. In a network game the computer of the first hero on the level chooses and tells the others
// (CMD_111_HUNT). Hunts are not saved: a level entered again starts afresh.
// ===================================================================================================================

enum {
	TICKS_PER_SECOND = 20,
	LAMP_LOW_TICKS = 30 * TICKS_PER_SECOND,		// "burning low"
	LAMP_SHY_SECONDS = 10,						// shy monsters stop minding a lantern that is about to die
	BASE_LIGHT = 9,								// the light radius of a hero with nothing on
	GROUND_LAMPS = 16,
};

// the monsters that have set out for a hero (HUNTERS above)
static uchar Hunting[ Monsters_Max_Count ];		// the player (+ 1) a monster is coming for, 0 = none
static uchar HuntTries[ Monsters_Max_Count ];	// its tries since it last got closer
static int HuntLevel = -1;						// the level these are about
static int HuntWait = 0;						// ticks until the next monster sets out
struct HuntMap { int level, row, col; unsigned made; ushort steps[ FineMap_112 ][ FineMap_112 ]; };
static HuntMap HuntMaps[ 4 ];					// for each hero, the way to them from everywhere
static void HuntTick();

// what each player's lantern does: 0 = none burning, 1 = carried, 2 = held in a hand; and the seconds it has left
static int LampMode[ 4 ];
static int LampSeconds[ 4 ];

static void Say( int playerIndex, const char* text )
{
	if( playerIndex == CurrentPlayerIndex ) AddNewPlayerDescriptionSatusMessage( playerIndex, text );
}

bool HorrorIsLantern( const Item& item )
{
	return item.ItemCode != IC_M1_NONE && item.baseItemIndex == BI_2896_LANTERN;
}

// The levels that are dark without a lantern.
bool HorrorIsDarkLevel()
{
	if( !HorrorDarkLevels || Dungeon == DUN_0_TOWN ) return false;
	return is( Dungeon->graphType, DT_1_CHURCH, DT_2_CATACOMB, DT_5_CRYPT );
}

// Is the town held dim? A shader pass does it (dx_utility.cpp), so only where shaders draw the picture.
bool HorrorTownDim()
{
	return HorrorTownLight < 100 && DrawMode == 1 && !DDraw;
}

// the light radius of a lantern for a hero whose own radius is 'normal'
static int LampRadius( int normal, int mode )
{
	if( mode <= 0 ) return 0;
	int radius = ( normal * HorrorLanternPercent + 50 ) / 100;
	if( mode == 1 ) radius = ( radius + 1 ) / 2;
	return max( 1, min( 15, radius ) );
}

// The radius of the light that player gives off, where 'normal' is the radius that his items and perks give (the vision radius).
// -1 = no light at all.
int HorrorLightTarget( int playerIndex, int normal )
{
	if( (uint) playerIndex >= 4u || !HorrorIsDarkLevel() ) return normal;
	// only what items, perks and the like add to the hero's own radius ...
	const int own = ( Players[ playerIndex ].gameChanger & BIT( GC_9_NIGHT_KIN ) ) ? 7 : BASE_LIGHT;
	int radius = max( HorrorDarkGlow, normal - own );
	// ... or the lantern, whichever reaches farther
	radius = max( radius, LampRadius( normal, LampMode[ playerIndex ] ) );
	if( radius <= 0 ) return -1;
	return min( radius, 15 );
}

// ---------------------------------------------------------------------------------------------- sight

enum { SIGHT_RADIUS = 24 };
static uchar SightMap[ FineMap_112 ][ FineMap_112 ];	// 0 hidden, 1 reached by a line of sight, 2 a wall next to such a tile
static bool SightOn = false;							// SightMap is in use (this level, this setting)

static bool SightBlocks( int row, int col )
{
	if( (uint) row >= FineMap_112 || (uint) col >= FineMap_112 ) return true;
	return TileBlockSight[ FineMap[ row ][ col ] ] != 0;
}

// recursive shadow casting over one eighth of the circle; m turns the octant
static void SightCast( int row, int col, int first, float start, float end, const int* m )
{
	if( start < end ) return;
	float next = 0.0f;
	bool blocked = false;
	for( int d = first; d <= SIGHT_RADIUS && !blocked; ++d ){
		for( int dx = -d; dx <= 0; ++dx ){
			const float left = ( dx - 0.5f ) / ( -d + 0.5f ), right = ( dx + 0.5f ) / ( -d - 0.5f );
			if( start < right ) continue;
			if( end > left ) break;
			const int r = row + dx * m[ 0 ] - d * m[ 1 ];
			const int c = col + dx * m[ 2 ] - d * m[ 3 ];
			if( (uint) r < FineMap_112 && (uint) c < FineMap_112 ) SightMap[ r ][ c ] = 1;
			if( blocked ){
				if( SightBlocks( r, c ) ){ next = right; continue; }
				blocked = false;
				start = next;
			}else if( SightBlocks( r, c ) && d < SIGHT_RADIUS ){
				blocked = true;
				SightCast( row, col, d + 1, start, left, m );
				next = right;
			}
		}
	}
}

static void SightFrom( int row, int col )
{
	static const int octant[ 8 ][ 4 ] = {
		{ 1, 0, 0, 1 }, { 0, 1, 1, 0 }, { 0, -1, 1, 0 }, { -1, 0, 0, 1 },
		{ -1, 0, 0, -1 }, { 0, -1, -1, 0 }, { 0, 1, -1, 0 }, { 1, 0, 0, -1 } };
	if( (uint) row >= FineMap_112 || (uint) col >= FineMap_112 ) return;
	SightMap[ row ][ col ] = 1;
	for( const auto& m : octant ) SightCast( row, col, 1, 1.0f, 0.0f, m );
}

// Once per drawn frame, before the world is drawn (DrawIsoLand): what the current hero can see.
void HorrorSightUpdate()
{
	SightOn = HorrorFogOfWar && Dungeon != DUN_0_TOWN && Dungeon->graphType != DT_0_TOWN;
	if( !SightOn ) return;
	const Player& me = Players[ CurrentPlayerIndex ];
	memset( SightMap, 0, sizeof( SightMap ) );
	SightFrom( me.Row, me.Col );
	if( me.NextRow != me.Row || me.NextCol != me.Col ) SightFrom( me.NextRow, me.NextCol );	// half way between two tiles
	// the walls (and doors, and corner pieces) around the open tiles that are seen
	for( int r = 0; r < FineMap_112; ++r ){
		for( int c = 0; c < FineMap_112; ++c ){
			if( SightMap[ r ][ c ] != 1 || SightBlocks( r, c ) ) continue;
			for( int nr = r - 1; nr <= r + 1; ++nr ){
				for( int nc = c - 1; nc <= c + 1; ++nc ){
					if( (uint) nr < FineMap_112 && (uint) nc < FineMap_112 && !SightMap[ nr ][ nc ] && SightBlocks( nr, nc ) ) SightMap[ nr ][ nc ] = 2;
				}
			}
		}
	}
}

// Is this tile out of the hero's sight (so that nothing on it is drawn)?
bool HorrorHidden( int row, int col )
{
	return SightOn && Dungeon != DUN_0_TOWN && (uint) row < FineMap_112 && (uint) col < FineMap_112 && !SightMap[ row ][ col ];
}

// May the player point at, name or outline what is on this tile? thing: false = a monster, true = an item or object.
bool HorrorCanSee( int row, int col, bool thing )
{
	if( Dungeon == DUN_0_TOWN ) return true;
	if( (uint) row >= FineMap_112 || (uint) col >= FineMap_112 ) return true;
	const Player& me = Players[ CurrentPlayerIndex ];
	if( HorrorHidden( row, col ) ) return !thing && me.Infravision != 0;
	if( HorrorSightLight >= 15 || LightMap[ row ][ col ] <= HorrorSightLight ) return true;
	if( !thing ) return me.Infravision != 0;
	if( max( abs( row - me.Row ), abs( col - me.Col ) ) <= 1 ) return true;		// within reach: found by feel
	return MaxCountOfPlayersInGame == 1 && HasTrait( CurrentPlayerIndex, TraitId::Thief );
}

// Called after the game has worked out what is under the mouse: what cannot be seen is not there to point at.
void HorrorFilterCursor()
{
	if( Dungeon == DUN_0_TOWN || ( HorrorSightLight >= 15 && !SightOn ) ) return;
	if( CurMon != -1 && (uint) CurMon < (uint) Monsters_Max_Count ){
		const Monster& m = Monsters[ CurMon ];
		if( !HorrorCanSee( m.Row, m.Col, false ) && !HorrorCanSee( m.NextRow, m.NextCol, false ) ) CurMon = -1;
	}
	if( Cur.ItemID != -1 && !HorrorCanSee( Items[ Cur.ItemID ].MapRow, Items[ Cur.ItemID ].MapCol, true ) ) Cur.ItemID = -1;
	if( Cur.ObjectIndex != -1 && !HorrorCanSee( Objects[ Cur.ObjectIndex ].Row, Objects[ Cur.ObjectIndex ].Col, true ) ) Cur.ObjectIndex = -1;
}

// The darkest shade your own hero is drawn in (Draw.cpp DrawPlayer); -1 = at full brightness, as the original game does.
int HorrorHeroDarkCap()
{
	if( !HorrorDarkLevels || Dungeon == DUN_0_TOWN ) return -1;
	return HorrorHeroDark;
}

// ---------------------------------------------------------------------------------------------- the lantern

// Is an item really on the cursor? The game leaves the data of the last one in ItemOnCursor after it was put down.
static bool HoldingAnItem()
{
	return Cur.GraphicsID >= CM_12_ITEMS_PICS_START;
}

// every lantern the current hero carries: 'use' gets the item and whether it is in a hand
template<class Use> static void ForEachCarriedLantern( Use use )
{
	Player& me = Players[ CurrentPlayerIndex ];
	for( int slot : { (int) IS_LeftHand, (int) IS_RightHand } ){
		if( HorrorIsLantern( me.OnBodySlots[ slot ] ) ) use( me.OnBodySlots[ slot ], true );
	}
	for( int i = 0; i < me.InvItemCount; ++i ){
		if( HorrorIsLantern( me.InventorySlots[ i ] ) ) use( me.InventorySlots[ i ], false );
	}
	if( HoldingAnItem() && HorrorIsLantern( me.ItemOnCursor ) ) use( me.ItemOnCursor, false );
}

// A light source gives 'ticks' of burning: 1 = a lantern was filled to that, 0 = there is no lantern,
// -1 = what there is burns at least as long already.
static int FillLantern( int ticks )
{
	Item* best = nullptr;
	bool bestInHand = false, any = false;
	ForEachCarriedLantern( [&]( Item& item, bool inHand ){
		any = true;
		if( item.amount >= ticks ) return;
		if( !best || ( inHand && !bestInHand ) || ( inHand == bestInHand && item.amount < best->amount ) ){ best = &item; bestInHand = inHand; }
	} );
	if( !any ) return 0;
	if( !best ) return -1;
	best->amount = ticks;
	return 1;
}

// The current hero uses a light source (Object.cpp). True = the lantern took its fire.
bool HorrorLightLantern( bool largeSource )
{
	const int minutes = largeSource ? HorrorLanternLargeMinutes : HorrorLanternSmallMinutes;
	switch( FillLantern( minutes * 60 * TICKS_PER_SECOND ) ){
	case 0:  Say( CurrentPlayerIndex, "I have no lantern to light." );        return false;
	case -1: Say( CurrentPlayerIndex, "My lantern is burning well enough." ); return false;
	}
	// the fire catching (the meter above the panel shows the rest)
	if( HorrorLanternSound > 0 && HorrorLanternSound < S_COUNT ) PlayGlobalSound( HorrorLanternSound );
	return true;
}

// The tooltip lines for a lantern with that much left in it.
const char* HorrorLanternStatus( int fuel )
{
	static char text[ 48 ];
	if( fuel <= 0 ) return Dungeon == DUN_0_TOWN && HorrorTownDim() ? "Lit while in town" : "Not lit";
	const int seconds = ( fuel + TICKS_PER_SECOND - 1 ) / TICKS_PER_SECOND;
	sprintf( text, "Burns for %i:%02i more", seconds / 60, seconds % 60 );
	return text;
}

const char* HorrorLanternHint( int fuel )
{
	if( Dungeon == DUN_0_TOWN && HorrorTownDim() ) return fuel > 0 ? "Burns nothing in town" : "Elsewhere it needs a flame";
	return fuel > 0 ? "Full light only in a hand" : "Click a flame to light it";
}

// What another player (or the same one, from the rebroadcast) tells the game about a lantern: mode * 4096 + seconds.
void HorrorLanternFromNet( int playerIndex, int value )
{
	if( (uint) playerIndex >= 4u || playerIndex == CurrentPlayerIndex ) return;
	LampMode[ playerIndex ] = min( 2, ( value >> 12 ) & 3 );
	LampSeconds[ playerIndex ] = value & 4095;
}

void HorrorLanternResetPlayer( int playerIndex )
{
	if( (uint) playerIndex >= 4u ) return;
	LampMode[ playerIndex ] = 0;
	LampSeconds[ playerIndex ] = 0;
}

// -------- lit lanterns lying on the ground

struct GroundLamp { int item; i64 seed; int light, row, col; };
static GroundLamp Ground[ GROUND_LAMPS ];
static int GroundCount = 0;
static std::map<std::pair<int, i64>, unsigned> LastOnGround;	// (level, seed) -> the last tick the lantern was seen lying there
static unsigned LampClock = 0;
static bool GiveLantern = false;		// a game has just begun: the hero gets a lantern if he has none
static int MeterFuel = -1;				// the longest any carried lantern still burns, ticks; -1 = no lantern carried

// the lights of the level are gone (a new level, a loaded game): nothing to switch off
void HorrorLanternForgetLights()
{
	GroundCount = 0;
}

// switches the lanterns' lights off before the level is saved, so that they are not saved as part of it
void HorrorLanternLightsOff()
{
	if( !GroundCount ) return;
	for( int i = 0; i < GroundCount; ++i ) LightOff( Ground[ i ].light );
	GroundCount = 0;
	ProcessLightList();
}

void HorrorLanternNewGame()
{
	HuntLevel = -1;
	HorrorLanternForgetLights();
	LastOnGround.clear();
	for( int i = 0; i < 4; ++i ) HorrorLanternResetPlayer( i );
	GiveLantern = true;
	MeterFuel = -1;
}

static void GroundLampTick( bool timePasses )
{
	bool seen[ GROUND_LAMPS ] = {};
	const int level = (DUNGEON) Dungeon;
	const int radius = LampRadius( BASE_LIGHT, 2 );
	for( int n = 0; n < ItemsCount; ++n ){
		const int index = ItemActive[ n ];
		Item& item = Items[ index ];
		if( !HorrorIsLantern( item ) || item.amount <= 0 ) continue;
		if( timePasses ){
			const std::pair<int, i64> key( level, (i64) item.seed );
			const auto found = LastOnGround.find( key );
			if( found != LastOnGround.end() && LampClock - found->second > 1 ){		// it burned on while we were away
				item.amount -= (int) min( LampClock - found->second - 1, (unsigned) item.amount );
			}
			LastOnGround[ key ] = LampClock;
			if( item.amount <= 0 || --item.amount <= 0 ){ item.amount = 0; continue; }
		}
		int g = 0;
		while( g < GroundCount && !( Ground[ g ].item == index && Ground[ g ].seed == (i64) item.seed && Ground[ g ].row == item.MapRow && Ground[ g ].col == item.MapCol ) ) ++g;
		if( g == GroundCount ){
			if( GroundCount >= GROUND_LAMPS ) continue;
			const int light = AddLight( item.MapRow, item.MapCol, radius );
			if( light < 0 ) continue;
			Ground[ GroundCount++ ] = { index, (i64) item.seed, light, item.MapRow, item.MapCol };
		}
		seen[ g ] = true;
	}
	// lights of lanterns that went out or were picked up
	int kept = 0;
	for( int g = 0; g < GroundCount; ++g ){
		if( seen[ g ] ) Ground[ kept++ ] = Ground[ g ];
		else LightOff( Ground[ g ].light );
	}
	GroundCount = kept;
	// and what was picked up while we are here is forgotten
	for( auto it = LastOnGround.begin(); timePasses && it != LastOnGround.end(); ){
		if( it->first.first == level && it->second != LampClock ) it = LastOnGround.erase( it );
		else ++it;
	}
}

// the lantern a hero starts with
static void GiveStartLantern()
{
	Player& me = Players[ CurrentPlayerIndex ];
	if( HoldingAnItem() ) return;
	bool has = false;
	ForEachCarriedLantern( [&]( Item&, bool ){ has = true; } );
	for( const auto& stowed : WeaponSwapItems ) if( stowed.baseItemIndex == BI_2896_LANTERN ) has = true;
	for( int n = 0; n < ItemsCount; ++n ) if( HorrorIsLantern( Items[ ItemActive[ n ] ] ) ) has = true;
	if( has ) return;
	if( !FullCreateAndPutItem( me.ItemOnCursor, BI_2896_LANTERN ) ) return;
	me.ItemOnCursor.amount = 0;
	me.ItemOnCursor.IsReqMet = true;
	AutoPutCursorToInventoryOrDrop();
	RecalcPlayer( CurrentPlayerIndex, 1 );
}

// burns the current hero's own lanterns and tells the others when what they can see of it changes
static void CarriedLampTick( bool timePasses )
{
	const bool burning = Dungeon != DUN_0_TOWN;		// in town every lantern shines, and none burns
	int mode = 0, ticks = 0, meter = -1;
	bool low = false, out = false;
	auto burn = [&]( int& fuel ){
		if( fuel <= 0 || !burning || !timePasses ) return;
		--fuel;
		if( fuel == LAMP_LOW_TICKS ) low = true;
		if( fuel == 0 ) out = true;
	};
	ForEachCarriedLantern( [&]( Item& item, bool inHand ){
		item.GraphicValue = HORROR_LANTERN_PIC;		// a lantern saved before it had a picture was drawn as a bottle
		burn( item.amount );
		meter = max( meter, (int) item.amount );
		if( item.amount <= 0 && burning ) return;
		mode = max( mode, inHand ? 2 : 1 );
		ticks = max( ticks, (int) item.amount );
	} );
	for( auto& stowed : WeaponSwapItems ){		// in the other weapon set: carried
		if( stowed.baseItemIndex != BI_2896_LANTERN ) continue;
		burn( stowed.amount );
		meter = max( meter, (int) stowed.amount );
		if( stowed.amount <= 0 && burning ) continue;
		mode = max( mode, 1 );
		ticks = max( ticks, (int) stowed.amount );
	}
	MeterFuel = meter;
	if( low ) Say( CurrentPlayerIndex, "My lantern is burning low." );
	if( out ) Say( CurrentPlayerIndex, "My lantern has gone out." );

	const int seconds = min( 4095, ( ticks + TICKS_PER_SECOND - 1 ) / TICKS_PER_SECOND );
	LampMode[ CurrentPlayerIndex ] = mode;
	LampSeconds[ CurrentPlayerIndex ] = seconds;
	static int sent = 0, resend = 0;
	const int value = mode * 4096 + seconds;
	if( MaxCountOfPlayersInGame != 1 && ( value != sent || ( value && ++resend >= 5 * TICKS_PER_SECOND ) ) ){
		sent = value;
		resend = 0;
		NetSendCmdParam1( 0, CMD_110_LANTERN, (ushort) value );
	}
}

// Burns the lanterns (if time passes) and keeps the heroes' lights at what they should be.
static void LampsAndLights( bool timePasses )
{
	if( timePasses ) ++LampClock;
	if( HorrorLantern ){
		if( GiveLantern ){ GiveLantern = false; GiveStartLantern(); }
		CarriedLampTick( timePasses );
		if( Dungeon != DUN_0_TOWN ) GroundLampTick( timePasses );
		else HorrorLanternLightsOff();
	}

	// the lights of the heroes on this level follow their lanterns and the level
	static int sentIndex[ 4 ] = { -2, -2, -2, -2 }, sentRadius[ 4 ] = { -2, -2, -2, -2 };	// (-1 is a radius: no light)
	for( int i = 0; i < 4; ++i ){
		Player& player = Players[ i ];
		const bool mine = i == CurrentPlayerIndex;
		if( !player.IsExists || !( Dungeon == player.dungeon ) || player.LightIndex < 0 || HasTrait( i, TraitId::Thief )
		 || ( !mine && ( player.lvlChanging || !HorrorIsDarkLevel() ) ) ){
			sentIndex[ i ] = -2;
			continue;
		}
		const int want = HorrorLightTarget( i, mine ? player.LightRadius : max( (int) player.LightRadius, (int) BASE_LIGHT ) );
		if( want != sentRadius[ i ] || player.LightIndex != sentIndex[ i ] ){
			ChangeLightRadius( player.LightIndex, want );
			sentRadius[ i ] = want;
			sentIndex[ i ] = player.LightIndex;
		}
	}
}

// Once per game tick (ProcessPlayers).
void HorrorDarkTick()
{
	LampsAndLights( true );
	HuntTick();
}

// A tick of turn-based play in which time stands still: nothing burns and nobody hunts, but a lantern that is taken in hand,
// put away or put down shines at once.
void HorrorDarkStill()
{
	LampsAndLights( false );
}

// The lantern lights the shader draws (dx_utility.cpp), up to 'maxCount': the warm tint on a dark level, the light itself in the
// dim town.
int HorrorWarmSpots( HorrorSpot* spots, int maxCount )
{
	if( !HorrorLantern || !gbRunGame ) return 0;
	const bool town = Dungeon == DUN_0_TOWN;
	if( town ? !HorrorTownDim() : !HorrorIsDarkLevel() || HorrorLanternWarmth <= 0 ) return 0;
	int count = 0;
	for( int i = 0; i < 4 && count < maxCount; ++i ){
		const Player& player = Players[ i ];
		if( !LampMode[ i ] || !player.IsExists || !( Dungeon == player.dungeon ) || player.lvlChanging || HasTrait( i, TraitId::Thief ) ) continue;
		spots[ count++ ] = { player.Row, player.Col, player.xOfs, player.yOfs, LampRadius( BASE_LIGHT, LampMode[ i ] ) };
	}
	if( town ){		// a lantern that lies about in town shines too, lit or not
		for( int n = 0; n < ItemsCount && count < maxCount; ++n ){
			const Item& item = Items[ ItemActive[ n ] ];
			if( HorrorIsLantern( item ) ) spots[ count++ ] = { item.MapRow, item.MapCol, 0, 0, LampRadius( BASE_LIGHT, 2 ) };
		}
	}else{
		for( int g = 0; g < GroundCount && count < maxCount; ++g ){
			if( HorrorHidden( Ground[ g ].row, Ground[ g ].col ) ) continue;
			spots[ count++ ] = { Ground[ g ].row, Ground[ g ].col, 0, 0, LampRadius( BASE_LIGHT, 2 ) };
		}
	}
	return count;
}

// ---------------------------------------------------------------------------------------------- the fuel meter
// The progress bar of the original game (ui_art\prog_bg.pcx empty, prog_fil.pcx full) shrunk to a small meter above the left
// end of the main panel, under the "Stats" button: how long the lantern still burns, out of what the best light source gives.
enum {
	METER_W = 91, METER_H = 15,					// on screen
	METER_ART_W = 228, METER_ART_H = 38,		// the art (its last four columns are the see-through color)
	METER_IN_LEFT = 6, METER_IN_WIDTH = 216,	// the part of the art that fills up
	METER_X = 3, METER_Y = 336,					// in the 640 x 480 frame of the interface
};
static uchar MeterEmpty[ METER_H ][ METER_W ], MeterFull[ METER_H ][ METER_W ];

// a whole file of the game
static bool GameFile( const char* name, std::vector<uchar>& data )
{
	HANDLE file = nullptr;
	if( !SFileOpenFile( name, &file ) ) return false;
	const DWORD size = File_GetSize( file, nullptr );
	data.resize( size < 4000000 ? size : 0 );
	const bool read = !data.empty() && File_Read( file, &data[ 0 ], size );
	File_Close( file );
	return read;
}

// a picture (256 color PCX), shrunk to the meter and matched to the colors all levels share: black and 128 .. 254
static bool LoadMeterArt( const char* name, const std::vector<uchar>& colors, uchar (&out)[ METER_H ][ METER_W ] )
{
	std::vector<uchar> data;
	if( !GameFile( name, data ) || data.size() < 128 + 769 || data[ 0 ] != 10 || data[ 3 ] != 8 || data[ 65 ] != 1 ) return false;
	const int width = ( data[ 8 ] | data[ 9 ] << 8 ) - ( data[ 4 ] | data[ 5 ] << 8 ) + 1;
	const int height = ( data[ 10 ] | data[ 11 ] << 8 ) - ( data[ 6 ] | data[ 7 ] << 8 ) + 1;
	const int stride = data[ 66 ] | data[ 67 ] << 8;
	if( width < METER_ART_W || height < METER_ART_H || height > 1024 || stride < width || stride > 4096 ) return false;
	std::vector<uchar> pixels( stride * height );
	const size_t end = data.size() - 769;		// the palette follows the picture
	for( size_t from = 128, to = 0; from < end && to < pixels.size(); ){
		uchar value = data[ from++ ];
		int run = 1;
		if( value >= 0xC0 ){ run = value & 0x3F; value = data[ from++ ]; }
		while( run-- && to < pixels.size() ) pixels[ to++ ] = value;
	}
	const uchar* palette = &data[ data.size() - 768 ];
	for( int y = 0; y < METER_H; ++y ) for( int x = 0; x < METER_W; ++x ){
		int sum[ 3 ] = { 0, 0, 0 }, count = 0;		// the art under this pixel, averaged
		for( int sy = y * METER_ART_H / METER_H; sy < ( y + 1 ) * METER_ART_H / METER_H; ++sy ){
			for( int sx = x * METER_ART_W / METER_W; sx < ( x + 1 ) * METER_ART_W / METER_W; ++sx ){
				const uchar* color = palette + pixels[ sy * stride + sx ] * 3;
				for( int k = 0; k < 3; ++k ) sum[ k ] += color[ k ];
				++count;
			}
		}
		int best = 0, bestAway = 0x7FFFFFFF;
		for( int i = 0; i < 255; i = i ? i + 1 : 128 ){
			const int r = colors[ i * 3 ] - sum[ 0 ] / count, g = colors[ i * 3 + 1 ] - sum[ 1 ] / count, b = colors[ i * 3 + 2 ] - sum[ 2 ] / count;
			const int away = 3 * r * r + 4 * g * g + 2 * b * b;
			if( away < bestAway ){ best = i; bestAway = away; }
		}
		out[ y ][ x ] = (uchar) best;
	}
	return true;
}

static void LoadMeter()
{
	static bool tried = false;
	if( tried ) return;
	tried = true;
	std::vector<uchar> colors;
	if( GameFile( "levels\\towndata\\town.pal", colors ) && colors.size() >= 768
	 && LoadMeterArt( "ui_art\\prog_bg.pcx", colors, MeterEmpty ) && LoadMeterArt( "ui_art\\prog_fil.pcx", colors, MeterFull ) ) return;
	for( int y = 0; y < METER_H; ++y ) for( int x = 0; x < METER_W; ++x ){		// without the art: a plain bar in a gold frame
		const bool frame = !x || !y || x == METER_W - 1 || y == METER_H - 1;
		MeterEmpty[ y ][ x ] = frame ? 203 : 0;
		MeterFull[ y ][ x ] = frame ? 203 : 212;
	}
}

int HorrorLanternFullFuel()
{
	return max( HorrorLanternLargeMinutes, HorrorLanternSmallMinutes ) * 60 * TICKS_PER_SECOND;
}

// drawn after the main panel (Draw.cpp)
void HorrorDrawLanternMeter()
{
	if( !HorrorLantern || !HorrorLanternMeter || MeterFuel < 0 || SelectCurSpellMode || IsHELPVisible || Speech_IsPanelVisible ) return;
	DisplayObject area;
	SetupDisplayObject( area, ( ScreenWidth - GUI_Width ) / 2 + METER_X, ScreenHeight - GUI_Height + METER_Y, METER_W, METER_H );
	// not on top of a window that reaches down to it
	const struct { bool open; const DisplayObject& r; } windows[] = {
		{ IsCHARPanelVisible, CharPanelRect }, { IsQUESTPanelVisible, QuestPanelRect }, { IsStashPanelVisible, VisualStashPanel },
		{ IsVisualTradePanelVisible, VisualTradePanel }, { IsCraftPanelVisible, CraftPanel }, { IsEnchantPanelVisible, EnchantPanel },
		{ IsQuenchPanelVisible, QuenchPanel }, { IsTransmutePanelVisible, TransmutePanel }, { IsPowerupPanelVisible, PowerupPanel },
		{ IsPerksPanelVisible, PerksPanelPos }, { IsInfoWindowVisible, InfoWindowRect }, { IsINVPanelVisible, InventoryPanelRect },
		{ IsSpellBookVisible, SpellBookRect },
	};
	for( const auto& w : windows ){
		if( w.open && w.r.Left < area.Left + METER_W && w.r.Left + w.r.Width > area.Left && w.r.Top < area.Top + METER_H && w.r.Top + w.r.Heigth > area.Top ) return;
	}
	LoadMeter();
	const int full = HorrorLanternFullFuel();
	const int inLeft = METER_IN_LEFT * METER_W / METER_ART_W, inWidth = METER_IN_WIDTH * METER_W / METER_ART_W;
	const int filled = MeterFuel <= 0 || full <= 0 ? 0 : inLeft + max( 1, (int)( (i64) min( MeterFuel, full ) * inWidth / full ) );	// columns drawn full
	for( int y = 0; y < METER_H; ++y ){
		uchar* row = &WorkingSurface[ YOffsetHashTable[ area.Top + Screen_TopBorder + y ] + area.Left + Screen_LeftBorder ];
		for( int x = 0; x < METER_W; ++x ) row[ x ] = x < filled ? MeterFull[ y ][ x ] : MeterEmpty[ y ][ x ];
		// part of the interface: as bright as the panel, with no darkness, tint or overlay of the world on it
		if( LightSurface ) memset( LightSurface + ( row - WorkingSurface ), 0, METER_W );
		AlphaOverlayClearRow( row, METER_W );
		TintClearRow( row, METER_W );
	}
	HeatMask_AddUiRect( area );
}

// ---------------------------------------------------------------------------------------------- monsters

enum {
	HUNT_UNREACHED = 0xFFFF,
	HUNT_MIN_STEPS = 8,			// not one that stands right there
	HUNT_CHOICES = 6,			// one of this many nearest sets out
	HUNT_GIVE_UP = 200,			// tries without getting closer before a wedged monster stays where it is
};

static bool IsDoorAt( int row, int col )
{
	const int number = ObjectsMap[ row ][ col ];
	return number && is( Objects[ abs( number ) - 1 ].BaseObjectIndex, BO_1_CHURCH_DOOR_MAIN_DIAGONAL, BO_2_CHURCH_DOOR_COLLATERAL_DIAGONAL,
		BO_42_CATACOMB_DOOR_MAIN_DIAGONAL, BO_43_CATACOMB_DOOR_COLLATERAL_DIAGONAL, BO_74_CAVE_DOOR_MAIN_DIAGONAL, BO_75_CAVE_DOOR_COLLATERAL_DIAGONAL );
}

// a tile a monster that opens doors can get over: floor or a door, whoever happens to stand there
static bool HuntPasses( int row, int col )
{
	if( !In112( row, col ) ) return false;
	if( IsDoorAt( row, col ) ) return true;
	const int number = ObjectsMap[ row ][ col ];
	if( number && Objects[ abs( number ) - 1 ].isBlockWalking ) return false;
	return !IsCellBlocking( row, col );
}

// The steps from every tile of the level to a hero, round the walls and through the doors. Worked out again when the hero has
// moved, and once a second for the doors and barrels that change.
static const HuntMap& StepsTo( int playerIndex )
{
	HuntMap& map = HuntMaps[ playerIndex ];
	const Player& player = Players[ playerIndex ];
	if( map.level == (int)(DUNGEON) Dungeon && map.row == player.Row && map.col == player.Col && LampClock - map.made < TICKS_PER_SECOND ) return map;
	map.level = (int)(DUNGEON) Dungeon;
	map.row = player.Row;
	map.col = player.Col;
	map.made = LampClock;
	memset( map.steps, 0xFF, sizeof( map.steps ) );
	static ushort queue[ FineMap_112 * FineMap_112 ];		// row * FineMap_112 + col
	int head = 0, tail = 0;
	if( In112( map.row, map.col ) ){
		map.steps[ map.row ][ map.col ] = 0;
		queue[ tail++ ] = (ushort)( map.row * FineMap_112 + map.col );
	}
	while( head < tail ){
		const int row = queue[ head ] / FineMap_112, col = queue[ head ] % FineMap_112;
		++head;
		for( int dir = 0; dir < 8; ++dir ){
			const int toRow = row + RowDelta[ dir ], toCol = col + ColDelta[ dir ];
			if( !HuntPasses( toRow, toCol ) || map.steps[ toRow ][ toCol ] != HUNT_UNREACHED ) continue;
			if( RowDelta[ dir ] && ColDelta[ dir ]			// no cutting corners, and a door is taken straight on
			 && ( !HuntPasses( row, toCol ) || !HuntPasses( toRow, col )
			   || IsDoorAt( row, col ) || IsDoorAt( toRow, toCol ) || IsDoorAt( row, toCol ) || IsDoorAt( toRow, col ) ) ) continue;
			map.steps[ toRow ][ toCol ] = (ushort)( map.steps[ row ][ col ] + 1 );
			queue[ tail++ ] = (ushort)( toRow * FineMap_112 + toCol );
		}
	}
	return map;
}

static bool HuntTargetValid( int playerIndex )
{
	const Player& player = Players[ playerIndex ];
	return player.IsExists && Dungeon == player.dungeon && !player.lvlChanging && ( player.CurLife >> 6 ) > 0;
}

// an ordinary monster, one that may walk off on its own
static bool Roams( int monsterIndex )
{
	const Monster& monster = Monsters[ monsterIndex ];
	if( !monster.SpritePtr || monsterIndex < SummonMonsters_Count || monster.newBossId || monster.isBossPack ) return false;	// scripted and led monsters stay
	if( monster.flag & ( MF_1_INVISIBLE | MF_5_TARGET_MONSTER | MF_6_FRIENDLY ) ) return false;
	if( monster.SpritePtr->animation[ ANIM_1_WALK ].frameCount < 2 ) return false;		// has no walk
	return ( monster.CurrentLife >> 6 ) > 0 && !is( monster.ai, AI_12_Gargoyle, AI_15_Hidden, AI_27_Diablo );	// statues, lurkers and Diablo wait
}

static void HuntBegin( int monsterIndex, int playerIndex )
{
	Hunting[ monsterIndex ] = (uchar)( playerIndex + 1 );
	HuntTries[ monsterIndex ] = 0;
	Monsters[ monsterIndex ].flag |= MF_10_OPEN_DOORS;
}

static int HuntDelay()		// ticks until the next one: HorrorHuntSeconds, half to one and a half times
{
	return HorrorHuntSeconds * TICKS_PER_SECOND * ( 50 + rand() % 101 ) / 100;
}

static void HuntFollowLevel()
{
	if( HuntLevel == (int)(DUNGEON) Dungeon ) return;
	HuntLevel = (int)(DUNGEON) Dungeon;
	memset( Hunting, 0, sizeof( Hunting ) );
	for( HuntMap& map : HuntMaps ) map.level = -1;
	HuntWait = HuntDelay();
}

// another computer has sent a monster on its way (msg.cpp On_HUNT)
void HorrorHuntFromNet( int sender, int monsterIndex, int playerIndex )
{
	if( (uint) sender >= 4 || (uint) monsterIndex >= (uint) Monsters_Max_Count || (uint) playerIndex >= 4 || !( Dungeon == Players[ sender ].dungeon ) ) return;
	HuntFollowLevel();
	HuntBegin( monsterIndex, playerIndex );
}

// every game tick: now and then one of the monsters of the level sets out for one of the heroes on it
static void HuntTick()
{
	if( HorrorHuntSeconds <= 0 || !gbRunGame || Dungeon == DUN_0_TOWN || Dungeon->isQuest ) return;
	HuntFollowLevel();
	int heroes[ 4 ], count = 0;
	for( int i = 0; i < 4; ++i ) if( HuntTargetValid( i ) ) heroes[ count++ ] = i;
	if( !count || heroes[ 0 ] != CurrentPlayerIndex || --HuntWait > 0 ) return;	// one computer decides: that of the first hero here
	HuntWait = HuntDelay();
	const int target = heroes[ rand() % count ];		// rand(), not the game's random numbers
	const HuntMap& map = StepsTo( target );
	int nearest[ HUNT_CHOICES ], away[ HUNT_CHOICES ], found = 0;
	for( int k = 0; k < MonstersCount; ++k ){
		const int m = MonsterIndexes[ k ];
		if( Hunting[ m ] || Monsters[ m ].ActivationCounter || !Roams( m ) ) continue;
		const int steps = map.steps[ Monsters[ m ].Row ][ Monsters[ m ].Col ];
		if( steps == HUNT_UNREACHED || steps < HUNT_MIN_STEPS ) continue;
		int at = found;
		while( at && away[ at - 1 ] > steps ) --at;
		if( at >= HUNT_CHOICES ) continue;
		for( int j = min( found, HUNT_CHOICES - 1 ); j > at; --j ){ nearest[ j ] = nearest[ j - 1 ]; away[ j ] = away[ j - 1 ]; }
		nearest[ at ] = m;
		away[ at ] = steps;
		if( found < HUNT_CHOICES ) ++found;
	}
	if( !found ) return;
	const int pick = rand() % found;
	HuntBegin( nearest[ pick ], target );
	if( MaxCountOfPlayersInGame > 1 ) NetSendCmdParam2( 0, CMD_111_HUNT, (ushort) nearest[ pick ], (ushort) target );
	static int logged = 0;
	if( logged < 40 ){ ++logged; HorrorLog( "hunt: monster %i sets out for hero %i on floor %i, %i steps away", nearest[ pick ], target, (int)(DUNGEON) Dungeon, away[ pick ] ); }
}

// one step of a monster that is coming for someone; false = it is not (any more)
static bool HuntStep( int monsterIndex )
{
	Monster& monster = Monsters[ monsterIndex ];
	const int target = Hunting[ monsterIndex ] - 1;
	if( HuntLevel != (int)(DUNGEON) Dungeon || !HuntTargetValid( target ) ){ Hunting[ monsterIndex ] = 0; return false; }
	const HuntMap& map = StepsTo( target );
	const int here = map.steps[ monster.Row ][ monster.Col ];
	if( here == HUNT_UNREACHED || HuntTries[ monsterIndex ] >= HUNT_GIVE_UP ){ Hunting[ monsterIndex ] = 0; return false; }
	const int ahead = OrientationToTarget( monster.Row, monster.Col, map.row, map.col ) & 7;
	static const int turn[] = { 0, 1, 7, 2, 6, 3, 5, 4 };
	// to a tile that is closer; when those have been taken for a while, to one that is as close (round another monster, say)
	for( int wanted = here - 1; wanted <= here; ++wanted ){
		if( wanted == here && HuntTries[ monsterIndex ] < 10 ) break;
		for( int k = 0; k < countof( turn ); ++k ){
			const int dir = ( ahead + turn[ k ] ) & 7;
			const int row = monster.Row + RowDelta[ dir ], col = monster.Col + ColDelta[ dir ];
			if( !In112( row, col ) || map.steps[ row ][ col ] != wanted ) continue;
			if( IsDoorAt( row, col ) ){
				MonstersInteractWithDoors( monsterIndex );
				if( monster.CurAction != A_0_STAY ) return true;
			}
			if( MayMoveMonsterToDirection( monsterIndex, dir ) ){
				HuntTries[ monsterIndex ] = wanted < here ? 0 : (uchar)( HuntTries[ monsterIndex ] + 1 );
				StartMonsterWalk( monsterIndex, dir );
				return true;
			}
		}
	}
	++HuntTries[ monsterIndex ];
	return true;
}

// Is this tile within a few steps of a stairway (where a player may arrive)?
static bool NearStairs( int row, int col )
{
	for( const Warp& warp : Warps ) if( max( abs( row - warp.Row ), abs( col - warp.Col ) ) <= 7 ) return true;
	return false;
}

// A share of the monsters that have not noticed anyone yet walks about. True = this monster was dealt with this tick (instead of
// its AI). Uses the game's random numbers after the monster's own seed has been set, as the AI would.
bool HorrorWander( int monsterIndex )
{
	if( (uint) monsterIndex >= (uint) Monsters_Max_Count || Dungeon == DUN_0_TOWN || Dungeon->isQuest ) return false;
	Monster& monster = Monsters[ monsterIndex ];
	if( monster.ActivationCounter || monster.CurAction != A_0_STAY || !Roams( monsterIndex ) ) return false;
	if( Hunting[ monsterIndex ] && HuntStep( monsterIndex ) ) return true;
	if( HorrorWanderers <= 0 ) return false;

	// which ones walk, and which of those can open doors: fixed by the monster's number and the level's layout seed
	const unsigned h = ( (unsigned)( monsterIndex + 1 ) * 2654435761u ) ^ ( (unsigned) DungeonRandSeed[ (DUNGEON) Dungeon ] * 0x9E3779B1u );
	if( ( h >> 8 ) % 100 >= (unsigned) HorrorWanderers ) return false;
	if( ( h >> 20 ) % 100 < (unsigned) HorrorDoorOpeners ) monster.flag |= MF_10_OPEN_DOORS;

	uchar& steps = monster._unused[ 0 ];	// tiles left of the current stroll
	uchar& heading = monster._unused[ 1 ];
	if( !steps ){
		if( RNG( 60 ) ) return true;		// stands around: about three seconds on average
		heading = (uchar) RNG( 8 );
		steps = (uchar)( 3 + RNG( 12 ) );
	}
	heading &= 7;
	static const int turn[] = { 0, 1, 7, 2, 6 };	// straight on, else bend a little, else to the side
	for( int k = 0; k < countof( turn ); ++k ){
		const int dir = ( heading + turn[ k ] ) & 7;
		if( NearStairs( monster.Row + RowDelta[ dir ], monster.Col + ColDelta[ dir ] ) ) continue;
		if( MayMoveMonsterToDirection( monsterIndex, dir ) ){
			heading = (uchar) dir;
			--steps;
			StartMonsterWalk( monsterIndex, dir );
			return true;
		}
		if( k == 0 && ( monster.flag & MF_10_OPEN_DOORS ) ){		// a door ahead? open it and go on
			MonstersInteractWithDoors( monsterIndex );
			if( monster.CurAction != A_0_STAY ) return true;	// (on Hard it may hit a barrel instead)
			if( MayMoveMonsterToDirection( monsterIndex, dir ) ){ --steps; StartMonsterWalk( monsterIndex, dir ); return true; }
		}
	}
	steps = 0;		// nowhere to go: stand, then another way
	return true;
}

// Does this monster hesitate instead of closing in this tick? Called where the AI of an ordinary monster would run.
bool HorrorShyHolds( int monsterIndex )
{
	if( !HorrorShyMonsters || (uint) monsterIndex >= (uint) Monsters_Max_Count ) return false;
	Monster& monster = Monsters[ monsterIndex ];
	if( monster.CurAction != A_0_STAY || !monster.ActivationCounter || !monster.SpritePtr ) return false;
	if( monster.newBossId || monster.isBossPack ) return false;
	if( monsterIndex < SummonMonsters_Count || (monster.flag & (MF_5_TARGET_MONSTER | MF_6_FRIENDLY)) ) return false;
	if( monster.CurrentLife < monster.BaseLife ) return false;			// hurt: it fights
	switch( monster.ai ){
	case AI_0_Zombie: case AI_2_Skel_Melee: case AI_4_Scavenger: case AI_6_Goat_Melee: case AI_8_Fallen_One: break;
	default: return false;
	}
	if( ( ( (unsigned)( monsterIndex + 1 ) * 2654435761u ) >> 16 ) % 100 >= (unsigned) HorrorShyPercent ) return false;

	// the nearest lantern bearer on this level whose lantern has more than ten seconds left
	int best = 1000, bestRow = 0, bestCol = 0, bestSeconds = 0;
	for( int i = 0; i < 4; ++i ){
		const Player& player = Players[ i ];
		if( !LampMode[ i ] || LampSeconds[ i ] <= LAMP_SHY_SECONDS || !player.IsExists || !( Dungeon == player.dungeon ) || player.lvlChanging ) continue;
		const int d = max( abs( monster.Row - player.Row ), abs( monster.Col - player.Col ) );
		if( d < best ){ best = d; bestRow = player.Row; bestCol = player.Col; bestSeconds = LampSeconds[ i ]; }
	}
	if( best < HorrorShyNear || best > HorrorShyRange ) return false;
	if( ( bestSeconds / 3 + monsterIndex ) % 3 == 0 ) return false;		// every third window of three seconds it creeps on
	const int dir = OrientationToTarget( monster.Row, monster.Col, bestRow, bestCol );
	if( (uint) dir < 8u ) monster.Orientation = dir;
	return true;
}
