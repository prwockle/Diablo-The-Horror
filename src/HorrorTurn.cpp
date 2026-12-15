#include "stdafx.h"

// ===================================================================================================================
// (horror) TURN-BASED PLAY -- for the Roguelike heroes (HorrorTurnBased: 0 = nobody, 1 = they, 2 = every single player)
//
// The world moves while your hero does something and stands still while he does not: the way David Brevik first drew the game,
// before it became real time. The game still runs its 20 ticks a second; a tick is left out when nothing calls for it.
// GameLogic (Main.cpp) asks HorrorTurnStep before every tick.
//
// A tick runs when
//   - the hero walks, attacks, casts, blocks, reels from a blow, dies or changes level, or has an order waiting to be carried out
//   - the wait key (HorrorTurnWaitKey, the period) is pressed: WAIT_TICKS of time, and on for as long as it is held
//   - something was used that takes effect at once (a potion, a book, a door, a chest, a shrine): HorrorTurnItemTicks
//   - the hero's own arrows and spells are still on their way (HorrorTurnOwnShots)
//   - a level has just been entered (WARMUP_TICKS), or Diablo is dying
// While it stands still, monsters, missiles, objects, the hero's clocks (cooldowns, regeneration, spell timers) and the fuel of
// the lanterns are left alone. The cursor, the interface, items, lights, sight and the sounds go on (HorrorDarkStill and
// HorrorSoundTick, GameLogic).
// Single player only: other players cannot be stopped. The town is never stopped.
// ===================================================================================================================

enum {
	WAIT_TICKS   = 8,		// what a press of the wait key lets pass: about the time of a step
	WARMUP_TICKS = 10,		// ... and entering a level
	ORDER_TICKS  = 4,		// how long an order that cannot be carried out keeps the world going
	SHOT_TICKS   = 60,		// ... and the hero's own missiles, at the most
	YOUNG_TICKS  = 12,		// a missile this new is still happening, even if it does not travel (a blast, a teleport)
	OWED_MAX     = 200,
	FORGET_TICKS = 40,		// a monster out of sight for this long (of world time) is news when it shows again
};

static int Owed;				// ticks that are to run whatever the hero does
static bool WaitHeld;			// the wait key went down in the game and has not come up
static int Waited;				// ticks in a row spent on the same waiting order
static unsigned Order;			// that order, as one number
static int Shot;				// ticks in a row spent on the hero's own missiles alone
static int Level = -1;			// the level all of this belongs to
static bool Frozen;				// the last tick was left out
static unsigned Clock;			// ticks the world has moved on this level, from FORGET_TICKS + 1
static unsigned LastSeen[ Monsters_Max_Count ];	// the Clock at which each monster was last in sight

static bool On()
{
	return HorrorTurnBased > 0 && MaxCountOfPlayersInGame == 1 && ( HorrorTurnBased > 1 || Players[ CurrentPlayerIndex ].horrorStyle & HS_ROGUELIKE )
		&& Dungeon != DUN_0_TOWN && ( Dungeon->genType || Dungeon->isQuest );
}

static void Reset()
{
	Owed = 0;
	WaitHeld = false;
	Waited = 0;
	Order = 0;
	Shot = 0;
	Frozen = false;
	Clock = FORGET_TICKS + 1;
	memset( LastSeen, 0, sizeof( LastSeen ) );
}

void HorrorTurnNewGame()
{
	Reset();
	Level = -1;
}

bool HorrorTurnFrozen()
{
	return Frozen;
}

// A key went down in the game (Main.cpp KeyPressHandler). True = it was the wait key.
bool HorrorTurnKey( int key )
{
	if( !HorrorTurnWaitKey || key != HorrorTurnWaitKey || !On() ) return false;
	if( Owed < WAIT_TICKS ) Owed = WAIT_TICKS;
	WaitHeld = true;
	return true;
}

// Something took effect at once (a potion, an elixir, a book, an object used, a monster pushed by telekinesis): it takes time too.
void HorrorTurnSpend()
{
	if( On() ) Owed = min( Owed + HorrorTurnItemTicks, (int) OWED_MAX );
}

// the hero's order that is not carried out yet, as one number; 0 = there is none
static unsigned WaitingOrder( const Player& player )
{
	if( player.walkPath[ 0 ] == PCMD_M1_NOTHING && player.destAction == PCMD_M1_NOTHING ) return 0;
	unsigned hash = 2166136261u;
	auto add = [&]( int value ){ hash = ( hash ^ (unsigned) value ) * 16777619u; };
	for( int i = 0; i < MaxPathStep_25; ++i ) add( player.walkPath[ i ] );
	add( player.destAction );
	add( player.destParam1 );
	add( player.destParam2 );
	return hash | 1;
}

static bool OwnShotsFlying()
{
	for( int i = 0; i < MissileAmount; ++i ){
		const Missile& missile = Missiles[ MissileIndexes[ i ] ];
		if( !missile.IsDeleted && missile.CasterType == CT_0_PLAYER && missile.CasterIndex == CurrentPlayerIndex
		 && ( missile.DeltaX || missile.DeltaY || missile.timeFrame < YOUNG_TICKS ) ) return true;
	}
	return false;
}

static bool InSight( const Monster& monster )
{
	return ( monster.CurrentLife >> 6 ) > 0 && monster.CurAction != A_6_DEATH && !( monster.flag & ( MF_1_INVISIBLE | MF_6_FRIENDLY ) )
		&& In112( monster.Row, monster.Col ) && ( FlagMap[ monster.Row ][ monster.Col ] & CF_2_VISIBLE_BY_PLAYER )
		&& HorrorCanSee( monster.Row, monster.Col, false );
}

// A monster comes into sight while the hero is on his way somewhere: he stops. An attack he has ordered goes on.
static void LookForMonsters( Player& player )
{
	bool news = false;
	for( int i = 0; i < MonstersCount; ++i ){
		const int m = MonsterIndexes[ i ];
		if( m < SummonMonsters_Count || !InSight( Monsters[ m ] ) ) continue;
		if( Clock - LastSeen[ m ] > FORGET_TICKS ) news = true;
		LastSeen[ m ] = Clock;
	}
	if( !news || !HorrorTurnStopOnSight || player.walkPath[ 0 ] == PCMD_M1_NOTHING
	 || is( player.destAction, PCMD_20_MELEE_ATTACK_TO_MONSTER, PCMD_22_RANGE_ATTACK_TO_MONSTER, PCMD_24_CAST_SPELL_TO_MONSTER ) ) return;
	ClearPlayerPath( CurrentPlayerIndex );
	player.destAction = PCMD_M1_NOTHING;
}

// Before every tick (Main.cpp GameLogic): does the world move in it?
bool HorrorTurnStep()
{
	if( !On() ){
		Frozen = false;
		Level = -1;
		return true;
	}
	if( Level != (int)(DUNGEON) Dungeon ){		// a level has just been entered
		Reset();
		Level = (int)(DUNGEON) Dungeon;
		Owed = WARMUP_TICKS;
		HorrorLog( "turn-based: level %i", Level );
	}
	Player& me = Players[ CurrentPlayerIndex ];
	LookForMonsters( me );

	bool run = IsPlayerDead || UberDiabloKilled || me.lvlChanging || me.CurAction != PCA_0_STAND;
	const unsigned order = WaitingOrder( me );
	if( run || order != Order ){
		Order = order;
		Waited = 0;
	}
	if( run ) Shot = 0;
	if( !run && order && Waited < ORDER_TICKS ){		// the order is carried out in a tick; one that never is must not keep time going
		++Waited;
		run = true;
		Shot = 0;
	}
	if( Owed > 0 ){
		--Owed;
		run = true;
	}
	if( WaitHeld ){
		if( GetAsyncKeyState( HorrorTurnWaitKey ) < 0 ) run = true;
		else WaitHeld = false;
	}
	if( !HorrorTurnOwnShots || !OwnShotsFlying() ) Shot = 0;
	else if( !run && Shot < SHOT_TICKS ){
		++Shot;
		run = true;
	}
	if( run ) ++Clock;
	Frozen = !run;
	return run;
}
