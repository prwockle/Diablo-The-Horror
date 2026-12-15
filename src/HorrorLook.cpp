#include "stdafx.h"
#include "MenuPortrait.h"
#include <map>
#include <string>

// ===================================================================================================================
// (horror) APPEARANCE -- how a hero is DRAWN, independent of what the hero IS.
//
// A hero has two look bytes (Player::lookSet, Player::lookPal; saved in the hero file, sent to the other players with the
// rest of the hero's info, chosen on the appearance screen of hero creation):
//
//   lookSet  0      the hero's own sprites (nothing in this file does anything)
//            1..6   the sprite set of base class PC_0..PC_5 (+1): Warrior, Archer, Mage, Monk, Rogue, Savage
//            7..9   a humanoid monster: Goatman (mace or bow, by the weapon), Skeleton (axe, sword and shield, or bow, by the
//                   weapon), Dark Mage (by the armour). Their sprites come from the monster files (nwahds), re-timed the same way.
//   lookPal  0      the colours that go with the look (own subclass colours when lookSet is 0)
//            k      the k-th entry (1-based) of that sprite set's palette list below
//
// Only the SPRITES change. Hit frames, speed, damage, skills and everything else still come from the hero's real class.
// The animation frame counts are the one thing the game never reads from the files (SetPlrAnims takes them from class
// tables, and an animation whose file has fewer frames than the table says drops the hero back to standing, see the
// check in the player loop). So every look file is RE-TIMED while it is loaded: each direction is rebuilt with exactly
// the number of frames the real class expects (frames repeated or skipped evenly). The width of the sprites (AnimPitch*)
// is the look's own, taken in SetPlrAnims by running the class routine once more as the look class.
// ===================================================================================================================

struct LookPalette { char full; const char* name; }; // full = PFC_* whose TRN colouring is used, PFC_COUNT = the sprite's own colours
static const LookPalette PalWarrior[] = { {PFC_WARRIOR,"Warrior"}, {PFC_INQUISITOR,"Inquisitor"}, {PFC_GUARDIAN,"Guardian"}, {PFC_TEMPLAR,"Templar"}, {PFC_COUNT,"Original"} };
static const LookPalette PalArcher []  = { {PFC_ARCHER,"Archer"}, {PFC_SCOUT,"Scout"}, {PFC_SHARPSHOOTER,"Sharpshooter"}, {PFC_TRAPPER,"Trapper"}, {PFC_COUNT,"Original"} };
static const LookPalette PalMage   []  = { {PFC_MAGE,"Mage"}, {PFC_ELEMENTALIST,"Elementalist"}, {PFC_DEMONOLOGIST,"Demonologist"}, {PFC_NECROMANCER,"Necromancer"}, {PFC_BEASTMASTER,"Beastmaster"}, {PFC_WARLOCK,"Warlock"}, {PFC_COUNT,"Original"} };
static const LookPalette PalMonk   []  = { {PFC_MONK,"Monk"}, {PFC_KENSEI,"Kensei"}, {PFC_SHUGOKI,"Shugoki"}, {PFC_SHINOBI,"Shinobi"}, {PFC_COUNT,"Original"} };
static const LookPalette PalRogue  []  = { {PFC_ROGUE,"Thief"}, {PFC_ASSASSIN,"Assassin"}, {PFC_IRON_MAIDEN,"Iron Maiden"}, {PFC_BOMBARDIER,"Bombardier"}, {PFC_GLADIATRIX,"Gladiatrix"} };
static const LookPalette PalSavage []  = { {PFC_SAVAGE,"Savage"}, {PFC_BERSERKER,"Berserker"}, {PFC_EXECUTIONER,"Executioner"}, {PFC_THRAEX,"Thraex"}, {PFC_MURMILLO,"Murmillo"}, {PFC_DIMACHAERUS,"Dimachaerus"}, {PFC_DRUID,"Druid"}, {PFC_COUNT,"Original"} };

struct LookPaletteList { const LookPalette* list; int count; };
static const LookPaletteList LookPalettes[PC_COUNT] = {
	{ PalWarrior, countof(PalWarrior) }, { PalArcher, countof(PalArcher) }, { PalMage, countof(PalMage) },
	{ PalMonk,    countof(PalMonk)    }, { PalRogue,  countof(PalRogue)  }, { PalSavage, countof(PalSavage) },
};
static const char* LookSetNames[] = { "Your own", "Warrior", "Archer", "Mage", "Monk", "Thief", "Savage", "Goatman", "Skeleton", "Dark Mage", "Fallen One" };

// ---- the humanoid monsters ----
// The palettes are TRN files the monsters of that sprite set wear in the game; lookPal 0 is the standard colouring: the sprite
// as it is (Goatman, Skeleton) or, for the Mage sprites, Lazarus in light armour, the Cabalist in medium, the Magistrate as he is in heavy.
struct MonPalette { const char* name; const char* trn; };
static const MonPalette MonPalGoat[] = {
	{ "Gray", "Monsters\\GoatMace\\Gray.TRN" }, { "Red", "Monsters\\GoatMace\\Red.TRN" }, { "Beige", "Monsters\\GoatMace\\Beige.TRN" },
	{ "Night", "X\\moonclan.TRN" }, { "Blood", "X\\blodclan.TRN" }, { "Gloom", "X\\Goat17.TRN" }, { "Hatred", "X\\Goat_17x3.TRN" }, { "Rage", "X\\Goat_29_Rage_Clan.TRN" } };
static const MonPalette MonPalSkel[] = {
	{ "Black", "Monsters\\SkelAxe\\Black.TRN" }, { "Bone", "X\\Skeleton010-white.trn" }, { "Blue", "X\\zug_blue.TRN" },
	{ "Crimson", "X\\Skeleton005-crimson.trn" }, { "Orange", "X\\Skeleton008-orange.trn" }, { "Corpse", "Monsters\\SkelAxe\\Skelt.TRN" } };
static const MonPalette MonPalFallen[] = {
	{ "Pale", "Monsters\\FalSpear\\FallenT.TRN" }, { "Red", "X\\Fallen01.TRN" }, { "Green", "X\\Gremlin.TRN" }, { "Carver", "X\\Fallen03.TRN" },
	{ "Evil", "X\\Fallen05.TRN" }, { "Dark", "X\\Fallen04.TRN" }, { "Blue", "Monsters\\FalSpear\\Blue.TRN" }, { "Yellow", "Monsters\\falsword\\orange.TRN" }, { "Imp", "X\\S3.TRN" } };
static const MonPalette MonPalMage[] = {
	{ "Crimson", "Monsters\\Monsters\\TI.TRN" }, { "Cabalist", "Monsters\\Mage\\Cnselgd.TRN" }, { "Advocate", "Monsters\\Mage\\Cnselbk.TRN" },
	{ "Magistrate", "Monsters\\Mage\\Cnselg.TRN" }, { "Adept", "X\\Mage_04_Blue.TRN" } };
struct MonPaletteList { const MonPalette* list; int count; };
static const MonPaletteList MonPalettes[4] = {
	{ MonPalGoat, countof(MonPalGoat) }, { MonPalSkel, countof(MonPalSkel) }, { MonPalMage, countof(MonPalMage) }, { MonPalFallen, countof(MonPalFallen) } };
enum { MON_GOAT = 1, MON_SKEL = 2, MON_MAGE = 3, MON_FALLEN = 4 };

// ---- five more colors that every look offers after its own palettes (lookPal = the palettes + 1 .. + 5) ----
// Deep Blue, Poison, Black and White only recolor the CLOTHING: the colors of the sprite that the palettes of The Hell 4 for that
// sprite set (the TRN files of its palette list) change, in most of them. Skin, hair, metal and the rest stay. They are put over the
// plain sprite (not over the standard palette), whose colors those TRN files are about. Gold recolors everything.
// A color table can only point at colors the game's palette has, and the ramps the sprites use (indices 128..255, the same in every
// level) have no true green: Poison is the acid yellow-green ramp with dark olive. Deep Blue is the pure blue ramp, Black and
// White the dark and light ends of the grey ramp, Gold the tan / old gold ramp. Each color of the sprite that is recolored becomes
// the color of the chosen set that is as bright (index 0, the black of the outlines, stays).
enum { TINT_COUNT = 5, TINT_GOLD = 5 };
static const char* const TintNames[ TINT_COUNT ] = { "Deep Blue", "Poison", "Black", "White", "Gold" };

// 'base' of the palette functions: 0..5 = a hero class, 6..9 = Goatman, Skeleton, Dark Mage, Fallen One
int HorrorLookPaletteCount( int base )
{
	if( (uint)base < PC_COUNT ) return LookPalettes[base].count + TINT_COUNT;
	if( (uint)( base - PC_COUNT ) < 4u ) return MonPalettes[ base - PC_COUNT ].count + TINT_COUNT;
	return 0;
}
const char* HorrorLookPaletteName( int base, int index )
{
	int own = -1;
	const MonPalette* mon = 0;
	if( (uint)base < PC_COUNT ) own = LookPalettes[base].count;
	else if( (uint)( base - PC_COUNT ) < 4u ){ own = MonPalettes[ base - PC_COUNT ].count; mon = MonPalettes[ base - PC_COUNT ].list; }
	if( own < 0 || index < 0 ) return "";
	if( index >= own ) return index - own < TINT_COUNT ? TintNames[ index - own ] : "";
	return mon ? mon[ index ].name : LookPalettes[base].list[index].name;
}
const char* HorrorLookSetName( int lookSet )
{
	return (uint)lookSet < countof(LookSetNames) ? LookSetNames[lookSet] : "";
}
int HorrorLookSetCount()
{
	return 1 + PC_COUNT + 4;
}

// which sprite set of the monster the hero's gear asks for (PAW_* = the weapon set the game gives the hero for what it holds)
//   Goatman:     0 mace (one-handed things)    1 bow                  2 long mace (staff)           3 Goat Lord (axe)
//   Skeleton:    0 axe (one-handed things)     1 sword and shield     2 bow          3 big axe (axe, staff: the two-handed ones)
//   Fallen One:  0 spear (one-handed things, a bow too)   1 sword    2 the big Fallen (axe, staff)
//   Mage:        the armor, 0 light .. 2 heavy
static int MonsterVariant( int monster, int armorIndex, int paw )
{
	const bool twoHanded = is( paw, PAW_5_AXE, PAW_8_STAFF );
	if( monster == MON_GOAT ){
		if( paw == PAW_4_BOW ) return 1;
		if( paw == PAW_8_STAFF ) return 2;
		return paw == PAW_5_AXE ? 3 : 0;
	}
	if( monster == MON_FALLEN ){
		if( twoHanded ) return 2;
		return is( paw, PAW_2_SWORD, PAW_3_SWORD_SHIELD, PAW_10_SWORD_ONE ) ? 1 : 0;
	}
	if( monster == MON_SKEL ){
		if( paw == PAW_4_BOW ) return 2;
		if( twoHanded ) return 3;
		if( is( paw, PAW_1_SHIELD, PAW_2_SWORD, PAW_3_SWORD_SHIELD, PAW_7_MACE_SHIELD, PAW_9_STAFF_SHIELD, PAW_10_SWORD_ONE ) ) return 1;	// a sword, or a shield
		return 0;
	}
	return armorIndex < 0 ? 0 : armorIndex > 2 ? 2 : armorIndex;
}

// The width of the monster's sprites (what the game calls its animation size): the player code takes it as AnimPitch*.
int HorrorLookMonsterPitch( const LookInfo& li )
{
	if( li.monster == MON_GOAT && li.variant == 2 ) return 192;	// the long mace Goatman (Twilight Clan)
	if( li.monster == MON_GOAT && li.variant == 3 ) return 160;	// the Goat Lord
	if( li.monster == MON_SKEL && li.variant == 3 ) return 160;	// the big axe Skeleton (Skeletal Knight)
	return 128;
}

// The file of a monster look for one of the hero's animations. The monsters have no spell or block animation: spells use the
// Mage's cast (the others swing), a block the hit recovery, the turn-around the stand.
bool HorrorLookMonsterFile( const LookInfo& li, int animMask, char* out )
{
	static const char* const goat[4] = { "Monsters\\GoatMace\\Goat%c.CL2", "Monsters\\GoatBow\\GoatB%c.CL2", "Monsters\\Goat_Long_Mace\\GoatmanLongMace_%c.CL2", "Monsters\\GoatLord\\GoatL%c.CL2" };
	static const char* const fallen[3] = { "Monsters\\FalSpear\\Phall%c.CL2", "Monsters\\FalSword\\Fall%c.CL2", "Monsters\\BigFall\\Fallg%c.CL2" };
	static const char* const skel[4] = { "Monsters\\SkelAxe\\SklAx%c.CL2", "Monsters\\SkelSd\\SklSr%c.CL2", "Monsters\\SkelBow\\SklBw%c.CL2", "Monsters\\skelbigax\\_%c.CL2" };
	const char* pattern = 0;
	if( li.monster == MON_GOAT )      pattern = goat[ li.variant % 4 ];
	else if( li.monster == MON_FALLEN ) pattern = fallen[ li.variant % 3 ];
	else if( li.monster == MON_SKEL ) pattern = skel[ li.variant % 4 ];
	else if( li.monster == MON_MAGE ) pattern = "Monsters\\Mage\\Mage%c.cl2";
	if( !pattern ) return false;
	char c = 'a';
	switch( animMask ){
	case PAF_1_STAY:		c = 'n'; break;
	case PAF_2_WALK:		c = li.monster == MON_MAGE ? 'n' : 'w'; break;	// the Mage has no walk (one empty frame): he floats along in his stand
	case PAF_3_ATTACK:		c = 'a'; break;
	case PAF_4_GOT_HIT:		c = 'h'; break;
	case PAF_5_LIGHT_CAST:
	case PAF_6_FIRE_CAST:
	case PAF_7_MAGIC_CAST:	c = li.monster == MON_MAGE ? 's' : 'a'; break;
	case PAF_8_DEATH:		c = 'd'; break;
	case PAF_9_BLOCK:		c = 'h'; break;
	case PAF_10_TURNING:	c = 'n'; break;
	}
	_snprintf( out, 255, pattern, c );	// out has room for 256
	out[255] = 0;
	return true;
}

// The TRN file (0 = none) of a monster look.
const char* HorrorLookMonsterTrn( const LookInfo& li )
{
	if( li.monster < MON_GOAT || li.monster > MON_FALLEN ) return 0;
	const MonPaletteList& pl = MonPalettes[ li.monster - 1 ];
	if( li.pal > 0 && li.pal <= pl.count ) return pl.list[ li.pal - 1 ].trn;
	if( li.tint ) return 0;	// one of the five extra colors goes over the plain sprite
	if( li.monster == MON_SKEL ){	// the standard colouring is the Skeleton Warrior's: the raw sprite is pink
		static const char* const white[4] = { "Monsters\\SkelAxe\\White.TRN", "X\\F1.trn", "Monsters\\SkelBow\\White.TRN", 0 };	// the big axe sprite: as it is
		return white[ li.variant % 4 ];
	}
	if( li.monster == MON_MAGE ){
		static const char* const byArmor[3] = { "Monsters\\Monsters\\TI.TRN", "Monsters\\Mage\\Cnselgd.TRN", 0 };
		return byArmor[ li.variant % 3 ];
	}
	return 0;
}

// lookSet / lookPal of a hero whose own class is ownClass (PC_*) and subclass ownFull (PFC_*) -> what it is drawn as.
// False = its own look, nothing to do.
bool HorrorLookResolveValues( uint lookSet, uint lookPal, int ownClass, int ownFull, LookInfo& li, int armorIndex, int paw )
{
	li.monster = li.variant = li.pal = li.tint = 0;
	if( !lookSet && !lookPal ) return false;
	if( lookSet >= 1 + PC_COUNT + 4 ) return false;
	if( lookSet >= 1 + PC_COUNT ){												// a humanoid monster
		if( (uint)ownClass >= PC_COUNT ) return false;
		li.monster = (char)( lookSet - PC_COUNT );
		li.base = (char) ownClass;												// the hero's own class: nothing of a class look applies
		li.full = (char) PFC_COUNT;
		li.paletteBase = (char) ownFull;
		const uint own = (uint) MonPalettes[ li.monster - 1 ].count;
		if( lookPal > own ) li.tint = lookPal - own <= TINT_COUNT ? (char)( lookPal - own ) : 0;	// one of the six extra colors, over the standard ones
		else li.pal = (char) lookPal;
		li.variant = (char) MonsterVariant( li.monster, armorIndex, paw );
		return true;
	}
	const int base = lookSet ? lookSet - 1 : ownClass;
	if( (uint)base >= PC_COUNT ) return false;
	const LookPaletteList& pl = LookPalettes[ base ];
	li.base = (char) base;
	li.paletteBase = pl.list[0].full;
	if( lookPal > (uint) pl.count ) li.tint = lookPal - pl.count <= TINT_COUNT ? (char)( lookPal - pl.count ) : 0;	// one of the six extra colors, over the standard ones
	if( li.tint ){
		li.full = (char) PFC_COUNT;									// the plain sprite
	}else if( lookPal && lookPal <= (uint) pl.count ){
		li.full = pl.list[ lookPal - 1 ].full;
	}else if( lookSet ){
		li.full = pl.list[0].full;
	}else{
		li.full = (char) ownFull;
	}
	return true;
}

// Works out what a hero in the game is drawn as. False = the hero's own look, nothing to do.
bool HorrorLookResolve( uint playerIndex, LookInfo& li )
{
	if( playerIndex >= PlayersMax_4 ) return false;
	const Player& player = Players[ playerIndex ];
	uint lookSet = player.lookSet, lookPal = player.lookPal;
	if( ( HorrorTestLook || HorrorTestLookPal ) && playerIndex == (uint) CurrentPlayerIndex ){ // test helper (config.ini)
		lookSet = HorrorTestLook; lookPal = HorrorTestLookPal;
	}
	if( player.fullClassId == PFC_DRUID ) return false;										// her forms are drawn from the savage sets
	if( player.gameChanger & ( BIT(GC_28_SUPERMUTANT) | BIT(GC_29_ENCLAVE_SOLDIER) ) ) return false; // their own sprite sets
	const int app = player.Appearance;
	int paw = app & 0xF;
	if( HorrorTestPaw >= 0 && playerIndex == (uint) CurrentPlayerIndex ) paw = HorrorTestPaw;	// test helper (config.ini)
	return HorrorLookResolveValues( lookSet, lookPal, player.ClassID, player.fullClassId, li, (uint)( app >> 4 ) <= 2u ? app >> 4 : 2, paw );
}

bool HorrorFileExists( const char* fileName )
{
	HANDLE file;
	if( !File_Open( fileName, &file, ONE_TRY ) ) return false;
	File_Close( file );
	return true;
}

static bool LookSetHasAttack( int base, char armor, char weapon, bool twoHand )
{
	char look[16], fileName[256];
	sprintf( look, "%c%c%c%s", ClassAnim[ base ], armor, weapon, twoHand ? "2H" : "" );
	sprintf( fileName, "PlrGFX\\%s\\%s\\%sAT.CL2", ClassAnimName[ base ], look, look );
	return HorrorFileExists( fileName );
}

// The look's sprite set may not have the exact weapon the hero holds (a Warrior has no claws, a Mage no dual swords ...):
// pick the nearest one that exists. Changes weapon / twoHand only when the exact one is missing.
void HorrorLookFixSet( int base, char armor, char& weapon, bool& twoHand )
{
	if( LookSetHasAttack( base, armor, weapon, twoHand ) ) return;
	if( LookSetHasAttack( base, armor, weapon, !twoHand ) ){ twoHand = !twoHand; return; }
	static const char fallback[] = { 'N', 'S', 'M' };
	for( char w : fallback ){
		if( LookSetHasAttack( base, armor, w, false ) ){ weapon = w; twoHand = false; return; }
	}
}

// ---- re-timing a CL2 file ----------------------------------------------------------------------------------------
// CL2 layout: 8 uints = where each direction's clip starts. A clip: int frameCount, then frameCount + 1 offsets (relative to
// the clip start; frame i is [off[i], off[i+1]) , i = 1..count), then the frames. Frames hold no absolute offsets, so they
// can be copied, repeated and dropped freely.
// Returns the bytes written, 0 = it does not fit / is not a clip we understand.
static uint ResampleCL2( const uchar* src, uint srcSize, uchar* dst, uint capacity, int want )
{
	if( srcSize < 32 ) return 0;
	const uint* srcDirs = (const uint*) src;
	uint pos = 32;
	for( int dir = 0; dir < 8; ++dir ){
		const uint o = srcDirs[ dir ];
		if( o + 8 > srcSize ) return 0;
		const int frames = *(const int*)( src + o );
		if( frames < 1 || frames > 200 || o + 4 * (uint)( frames + 2 ) > srcSize ) return 0;
		const uint* tab = (const uint*)( src + o );
		const int count = want > 0 ? want : frames;
		const uint headerBytes = 4 + 4 * ( count + 1 );
		if( pos + headerBytes > capacity ) return 0;
		uint* outTab = (uint*)( dst + pos );
		outTab[0] = count;
		uint at = headerBytes;
		for( int i = 0; i < count; ++i ){
			const int j = (int)( (long long) i * frames / count );		// source frame, 0-based
			const uint a = tab[ 1 + j ], b = tab[ 2 + j ];
			if( b < a || o + b > srcSize ) return 0;
			if( pos + at + ( b - a ) > capacity ) return 0;
			outTab[ 1 + i ] = at;
			memcpy( dst + pos + at, src + o + a, b - a );
			at += b - a;
		}
		outTab[ 1 + count ] = at;
		( (uint*) dst )[ dir ] = pos;
		pos += at;
	}
	return pos;
}

// Loads a CL2 into dst, re-timed to 'want' frames per direction (0 = as it is). False: not found, or does not fit.
bool HorrorLookLoadCL2( const char* fileName, char* dst, uint capacity, int want )
{
	HANDLE file;
	if( !File_Open( fileName, &file, ONE_TRY ) ) return false;
	const uint size = File_GetSize( file, 0 );
	if( size < 32 ){ File_Close( file ); return false; }
	uchar* src = (uchar*) AllocMem( size );
	File_Read( file, src, size );
	File_Close( file );
	const bool ok = ResampleCL2( src, size, (uchar*) dst, capacity, want ) != 0;
	FreeMem( src );
	return ok;
}

// the frame count the real class expects for this animation (SetPlrAnims keeps them up to date); 0 = leave the file alone
int HorrorLookWantFrames( uint playerIndex, int animMask )
{
	const Player& p = Players[ playerIndex ];
	switch( animMask ){
	case PAF_1_STAY:		return p.StayAnimationFrameCount;
	case PAF_2_WALK:		return p.WalkAnimationFrameCount;
	case PAF_3_ATTACK:		return p.AttackAnimationFrameCount;
	case PAF_4_GOT_HIT:		return p.HitRecoveryAnimationFrameCount;
	case PAF_5_LIGHT_CAST:
	case PAF_6_FIRE_CAST:
	case PAF_7_MAGIC_CAST:	return p.SpellAnimationFrameCount;
	case PAF_8_DEATH:		return p.DeathAnimationFrameCount;
	case PAF_9_BLOCK:		return p.BlockAnimationFrameCount;
	}
	return 0;
}


// ===================================================================================================================
// THE APPEARANCE SCREEN (after the traits of hero creation): MSG_SELECT_APPEARANCE in Hell.cpp, resource
// SELAPPEARANCE_DIALOG. Five buttons: Continue, Look (next sprite set), Colors (next palette of that set), Armor
// (preview only: which armor set) and Voice (which of the four voice sets the hero speaks with, see the end of this file). A click on one of the three choosing buttons ends the dialog;
// Hell.cpp calls HorrorApprCycle and opens it again, like the traits screen does. The hero is shown, animated, in true colour
// over the left panel of the hero dialog (MenuPortrait.cpp: MenuPreview_*), in the town's idle animation with the colouring
// the game itself would give: the palette table above plus the TRN files of the subclasses (HorrorLookTrnFile below).
// ===================================================================================================================
extern int ClassDescriptionList[];
extern int CharParamNameList[];
extern int CharParamValueList[];

static int ApprArmor = 0;		// 0..2 = light, medium, heavy
static const int ApprDir = 0;	// the way the hero faces in the preview (0 = the viewer)

bool HorrorApprSkipped()
{
	return is( GameMode, GM_COLISEUM, GM_CLASSIC );	// same modes that have no traits: they are what they are
}

static int ApprOwnFull()
{
	return GetPlayerFullClass( PLAYER_CLASS(NewSaveInfo.Class), PLAYER_SUBLASS(NewSaveInfo.SubClass), PLAYER_SPECIALIZATION(NewSaveInfo.Specialization) );
}

void HorrorApprCycle( int buttonId )
{
	if( buttonId == ID_APPEAR_LOOK ){
		int next = NewSaveInfo.LookSet;
		next = ( next + 1 ) % HorrorLookSetCount(); // all of them: the Archer and Savage looks carry the colors of the classes that are gone (Scout, Sharpshooter, Trapper; Executioner, Thraex ...)
		NewSaveInfo.LookSet = (uchar) next;
		NewSaveInfo.LookPal = 0;
	}else if( buttonId == ID_APPEAR_PALETTE ){
		const int base = NewSaveInfo.LookSet ? NewSaveInfo.LookSet - 1 : NewSaveInfo.Class;
		NewSaveInfo.LookPal = (uchar)( ( NewSaveInfo.LookPal + 1 ) % ( HorrorLookPaletteCount( base ) + 1 ) );
	}else if( buttonId == ID_APPEAR_ARMOR ){
		ApprArmor = ( ApprArmor + 1 ) % 3;
	}else if( buttonId == ID_APPEAR_VOICE ){
		NewSaveInfo.LookMisc[0] = HorrorVoiceNext( NewSaveInfo.LookMisc[0] );	// 0 = the voice of the class, 1..4 = Warrior, Rogue, Sorcerer, Monk, 5 Savage, 6 Executioner, then the voice packs
		HorrorVoiceSample( NewSaveInfo.LookMisc[0], NewSaveInfo.Class );
	}
}

// ---- the colouring: which TRN file the game would apply (the table in LoadPlayerGFX, without the trait specials) ----
static const char* LookTrnFile( int full, int armorIndex )
{
	const int a = armorIndex;		// 0 light, 1 medium, 2 heavy
	switch( full ){
	case PFC_WARRIOR:		return "X\\plrtrn\\Warrior05blue2.TRN";
	case PFC_INQUISITOR:	return "X\\plrtrn\\Warrior04blue2beigeandorng2beige2.TRN";
	case PFC_GUARDIAN:		return a == 0 ? "X\\plrtrn\\Warrior03guardian2lite1.TRN" : "X\\plrtrn\\Warrior03guardian2.TRN";
	case PFC_TEMPLAR:		return a == 0 ? "X\\plrtrn\\Warrior01crimzo01lite2.TRN" : a == 1 ? "X\\plrtrn\\Templar02x2.TRN" : "X\\plrtrn\\Warrior01crimzo03plate1.TRN";
	case PFC_SCOUT:			return "X\\plrtrn\\Archer04red1.TRN";
	case PFC_SHARPSHOOTER:	return a == 2 ? "X\\plrtrn\\Archer02black02plate.TRN" : "X\\plrtrn\\Archer02black01upd1.TRN";
	case PFC_TRAPPER:		return "X\\plrtrn\\Archer03blue3.TRN";
	case PFC_MAGE:			return a == 0 ? "X\\plrtrn\\Mage07red01_v2.TRN" : a == 1 ? "X\\plrtrn\\Mage07red02chain.TRN" : "X\\plrtrn\\Mage07red01.TRN";
	case PFC_ELEMENTALIST:	return a == 1 ? "X\\plrtrn\\Mage01blue04mid1.TRN" : "X\\plrtrn\\Mage01blue04.TRN";
	case PFC_DEMONOLOGIST:	return a == 0 ? "X\\plrtrn\\Mage06neworange02lite3.TRN" : a == 1 ? "X\\plrtrn\\Mage06neworange01x1.TRN" : "X\\plrtrn\\Mage06neworange03heavy2.TRN";
	case PFC_NECROMANCER:	return a == 0 ? "X\\plrtrn\\Mage04Black02x1.TRN" : "X\\plrtrn\\Mage04Black02x2.TRN";
	case PFC_BEASTMASTER:	return "X\\plrtrn\\Mage02beige02x1darker1.TRN";
	case PFC_WARLOCK:		return a == 1 ? "X\\cadaver01.TRN" : "X\\plrtrn\\Mage05crimzee02darker1.TRN";
	case PFC_MONK:			return "X\\PLRTRN\\Monk01x3.TRN";
	case PFC_KENSEI:		return "X\\PLRTRN\\Monk06BlueImproved2.TRN";
	case PFC_SHUGOKI:		return "X\\PLRTRN\\Monk02RedBlackSkin.TRN";
	case PFC_SHINOBI:		return "X\\plrtrn\\Monk07crimzonPlusBlackSkin1.TRN";
	case PFC_ASSASSIN:		return "X\\plrtrn\\Rogue02assassin1lite1.TRN";
	case PFC_IRON_MAIDEN:	return a == 0 ? "X\\plrtrn\\Rogue01crimzee1lite1.TRN" : a == 1 ? "X\\plrtrn\\Rogue01crimzee1med1.TRN" : "X\\plrtrn\\Rogue01crimzee1plate1.TRN";
	case PFC_BOMBARDIER:	return a == 0 ? "X\\plrtrn\\Rogue03Bombardier1lite1.TRN" : a == 1 ? "X\\plrtrn\\Archer05goldValkyre1litearmor.TRN" : "X\\plrtrn\\Archer05goldValkyre2plate2.TRN";
	case PFC_GLADIATRIX:	return "CF\\SH\\CGM.TRN";
	case PFC_SAVAGE:		return a == 0 ? "X\\plrtrn\\Savage01fixt02.TRN" : "X\\plrtrn\\Savage01med2.TRN";
	case PFC_BERSERKER:		return a == 0 ? "X\\plrtrn\\Savage04blackish01lite2.TRN" : "X\\plrtrn\\Savage04blackish01mid1.TRN";
	case PFC_EXECUTIONER:	return a == 1 ? "X\\plrtrn\\Savage02exec03med4.TRN" : "X\\plrtrn\\Savage02exec02.TRN";
	case PFC_THRAEX:		return a == 0 ? "X\\plrtrn\\_Gladiator.TRN" : a == 1 ? "X\\plrtrn\\_Gladiator_Chain_1.TRN" : "X\\plrtrn\\_Gladiator2.TRN";
	case PFC_MURMILLO:		return "X\\plrtrn\\Mur01.TRN";
	case PFC_DIMACHAERUS:	return a == 0 ? "CF\\SH\\Belly.TRN" : a == 1 ? "X\\plrtrn\\Dimachaerus02Mail01.TRN" : "X\\plrtrn\\Dimachaerus01Plate01.TRN";
	case PFC_DRUID:			return "CF\\SH\\_ORNG2CRIMZEE-BLUE.trn";
	}
	return 0;	// the sprite's own colours (Archer, Rogue, the ones with no TRN)
}

// ---- the preview picture ----
struct ApprPreview
{
	uchar* cl2;				// the idle animation as it is in the file
	uint   size;
	int    frames;
	int    pitch;
	uint   dirOfs[8];
	uchar  trn[256];
	bool   haveTrn;
	bool   tried;			// loaded (or failed) for 'key': do not try again
	int    frame;
	int    key[6];			// what it was loaded for
	int    w, h;			// the picture buffer
};
static ApprPreview Pv = {};
static uchar TownPal[768];
static int TownPalState;	// 0 not tried, 1 loaded, 2 not there (grey)

static uchar* ReadWholeFile( const char* name, uint& size )
{
	HANDLE file;
	size = 0;
	if( !File_Open( name, &file, ONE_TRY ) ) return 0;
	const uint n = File_GetSize( file, 0 );
	if( !n || n > 20000000 ){ File_Close( file ); return 0; }
	uchar* data = (uchar*) AllocMem( n );
	File_Read( file, data, n );
	File_Close( file );
	size = n;
	return data;
}

// The clothing of a sprite set: the colors (palette indices) that most of the TRN files of its palette list change. 'base' is as for the
// palette functions: 0..5 a hero class, 6..9 Goatman, Skeleton, Dark Mage, Fallen One.
static void ClothingOf( int base, bool* cloth )
{
	char names[ 64 ][ 96 ];
	int count = 0;
	auto add = [&]( const char* file ){
		if( !file || strlen( file ) >= sizeof( names[ 0 ] ) || count >= 64 ) return;
		for( int i = 0; i < count; ++i ) if( !stricmp( names[ i ], file ) ) return;
		strcpy( names[ count++ ], file );
	};
	if( (uint)base < PC_COUNT ){
		for( int k = 0; k < LookPalettes[ base ].count; ++k ){
			const int full = LookPalettes[ base ].list[ k ].full;
			if( full == PFC_COUNT ) continue;
			for( int a = 0; a < 3; ++a ) add( LookTrnFile( full, a ) );
		}
	}else if( (uint)( base - PC_COUNT ) < 4u ){
		const MonPaletteList& pl = MonPalettes[ base - PC_COUNT ];
		for( int k = 0; k < pl.count; ++k ) add( pl.list[ k ].trn );
		if( base - PC_COUNT == MON_SKEL - 1 ){ add( "Monsters\\SkelAxe\\White.TRN" ); add( "X\\F1.trn" ); add( "Monsters\\SkelBow\\White.TRN" ); }
		if( base - PC_COUNT == MON_MAGE - 1 ){ add( "Monsters\\Monsters\\TI.TRN" ); add( "Monsters\\Mage\\Cnselgd.TRN" ); }
	}
	int changed[ 256 ] = { 0 };
	int loaded = 0;
	for( int i = 0; i < count; ++i ){
		uint n = 0;
		uchar* t = ReadWholeFile( names[ i ], n );
		if( t && n >= 256 ){
			++loaded;
			for( int c = 0; c < 256; ++c ) if( t[ c ] != c ) ++changed[ c ];
		}
		if( t ) FreeMem( t );
	}
	const int need = loaded > 1 ? ( loaded + 1 ) / 2 : 1;	// changed by half of them or more
	for( int c = 0; c < 256; ++c ) cloth[ c ] = loaded ? changed[ c ] >= need : c >= 128;
}

// The color table (index -> index) of the extra color of a look (li.tint 1..5; none: 0), built from the town's palette, whose upper half
// (128..255) is the same in every level.
const uchar* HorrorLookTintTable( const LookInfo& li )
{
	static uchar tables[ 10 ][ TINT_COUNT + 1 ][ 256 ];
	static unsigned char state[ 10 ][ TINT_COUNT + 1 ];		// 0 not built yet, 1 ready, 2 the palette was not there
	const int tint = li.tint;
	const int base = li.monster ? PC_COUNT + li.monster - 1 : li.base;
	if( tint < 1 || tint > TINT_COUNT || (uint) base >= 10u ) return 0;
	if( !state[ base ][ tint ] ){
		state[ base ][ tint ] = 2;
		uint n = 0;
		uchar* pal = ReadWholeFile( "Levels\\TownData\\Town.pal", n );
		if( pal && n >= 768 ){
			int set[ 40 ], count = 0;
			const struct { int tint, from, to; } ranges[] = {
				{ 1, 128, 135 }, { 1, 0xB0, 0xB4 },			// Deep Blue: the pure blue ramp, the pale end of the blue-grey one
				{ 2, 144, 151 }, { 2, 0xCC, 0xCF },			// Poison: acid yellow to olive
				{ 3, 0xF9, 0xFE }, { 3, 0, 0 },				// Black: the dark end of the grey ramp
				{ 4, 0xF0, 0xF5 },							// White: the light end of it
				{ 5, 0xC0, 0xCF }, { 5, 145, 147 },			// Gold: the tan / old gold ramp with a little yellow
			};
			for( int r = 0; r < (int) countof( ranges ); ++r ){
				if( ranges[ r ].tint != tint ) continue;
				for( int i = ranges[ r ].from; i <= ranges[ r ].to && count < 40; ++i ) set[ count++ ] = i;
			}
			bool cloth[ 256 ];
			if( tint == TINT_GOLD ){ for( int c = 0; c < 256; ++c ) cloth[ c ] = true; }	// Gold: all over
			else ClothingOf( base, cloth );
			float bright[ 256 ];
			for( int i = 0; i < 256; ++i ) bright[ i ] = ( 0.299f * pal[ i * 3 ] + 0.587f * pal[ i * 3 + 1 ] + 0.114f * pal[ i * 3 + 2 ] ) / 255.0f;
			for( int a = 0; a < count; ++a ) for( int b = a + 1; b < count; ++b ) if( bright[ set[ b ] ] > bright[ set[ a ] ] ){ const int t = set[ a ]; set[ a ] = set[ b ]; set[ b ] = t; }
			const float hi = bright[ set[ 0 ] ], lo = bright[ set[ count - 1 ] ];
			uchar* table = tables[ base ][ tint ];
			for( int i = 0; i < 256; ++i ){
				table[ i ] = (uchar) i;
				if( i < 128 || !cloth[ i ] ) continue;		// 0 (the outlines) and what is not recolored stay
				float l = bright[ i ] / 0.98f;
				if( l > 1.0f ) l = 1.0f;
				const float target = lo + ( hi - lo ) * l;
				int best = set[ 0 ];
				float bestD = 1e9f;
				for( int k = 0; k < count; ++k ){
					float d = bright[ set[ k ] ] - target;
					if( d < 0 ) d = -d;
					if( d < bestD ){ bestD = d; best = set[ k ]; }
				}
				table[ i ] = (uchar) best;
			}
			state[ base ][ tint ] = 1;
		}
		if( pal ) FreeMem( pal );
	}
	return state[ base ][ tint ] == 1 ? tables[ base ][ tint ] : 0;
}

static void PvFree()
{
	if( Pv.cl2 ) FreeMem( Pv.cl2 );
	memset( &Pv, 0, sizeof( Pv ) );
}

static void PvLoad()
{
	const int ownClass = NewSaveInfo.Class, ownFull = ApprOwnFull();
	const int key[6] = { NewSaveInfo.LookSet, NewSaveInfo.LookPal, ApprArmor, ownClass, ownFull, 0 };
	if( Pv.tried && !memcmp( key, Pv.key, sizeof( key ) ) ) return;
	const int w = Pv.w, h = Pv.h;
	PvFree();
	Pv.w = w; Pv.h = h;
	memcpy( Pv.key, key, sizeof( key ) );
	Pv.tried = true;

	LookInfo li;
	if( !HorrorLookResolveValues( NewSaveInfo.LookSet, NewSaveInfo.LookPal, ownClass, ownFull, li, ApprArmor, PAW_0_NONE ) ){
		li.base = (char) ownClass; li.full = (char) ownFull; li.paletteBase = li.full; li.monster = li.variant = li.pal = li.tint = 0;
	}
	if( TownPalState == 0 ){
		uint n;
		uchar* p = ReadWholeFile( "Levels\\TownData\\Town.pal", n );
		if( p && n >= 768 ){ memcpy( TownPal, p, 768 ); TownPalState = 1; }
		else{ for( int i = 0; i < 256; ++i ) TownPal[ i*3 ] = TownPal[ i*3+1 ] = TownPal[ i*3+2 ] = (uchar) i; TownPalState = 2; }
		if( p ) FreeMem( p );
	}

	char set[16], file[256];
	if( li.monster ){
		// a monster look: its stand animation (the monster's idle)
		HorrorLookMonsterFile( li, PAF_1_STAY, file );
		Pv.cl2 = ReadWholeFile( file, Pv.size );
	}else{
		// what the hero would hold: the first weapon of the real class (the look takes the nearest set it has)
		static const char startWeapon[ PC_COUNT ] = { 'D', 'B', 'T', 'T', 'S', 'S' };
		const char armor = ArmorAnim[ ApprArmor ];
		char weapon = startWeapon[ (uint)ownClass < PC_COUNT ? ownClass : 0 ];
		bool twoHand = false;
		HorrorLookFixSet( li.base, armor, weapon, twoHand );
		sprintf( set, "%c%c%c%s", ClassAnim[ li.base ], armor, weapon, twoHand ? "2H" : "" );
		sprintf( file, "PlrGFX\\%s\\%s\\%sST.CL2", ClassAnimName[ li.base ], set, set );
		Pv.cl2 = ReadWholeFile( file, Pv.size );
		if( !Pv.cl2 ){
			sprintf( file, "PlrGFX\\%s\\%s\\%sAS.CL2", ClassAnimName[ li.base ], set, set );
			Pv.cl2 = ReadWholeFile( file, Pv.size );
		}
	}
	if( !Pv.cl2 ) return;
	if( Pv.size < 64 ){ FreeMem( Pv.cl2 ); Pv.cl2 = 0; return; }
	memcpy( Pv.dirOfs, Pv.cl2, 32 );
	for( int d = 0; d < 8; ++d ) if( Pv.dirOfs[d] + 8 > Pv.size ){ FreeMem( Pv.cl2 ); Pv.cl2 = 0; return; }
	Pv.frames = *(int*)( Pv.cl2 + Pv.dirOfs[0] );
	if( Pv.frames < 1 || Pv.frames > 60 ){ FreeMem( Pv.cl2 ); Pv.cl2 = 0; return; }
	Pv.pitch = li.monster ? HorrorLookMonsterPitch( li ) : li.base == PC_3_MONK ? 112 : 96;		// the widths SetPlrAnims gives the stay animation
	if( const char* trnFile = li.monster ? HorrorLookMonsterTrn( li ) : LookTrnFile( li.full, ApprArmor ) ){
		uint n;
		uchar* t = ReadWholeFile( trnFile, n );
		if( t && n >= 256 ){
			memcpy( Pv.trn, t, 256 );
			if( li.monster ) for( int i = 0; i < 256; ++i ) if( Pv.trn[i] == 255 ) Pv.trn[i] = 0;	// as ColorMonsterSprite does
			Pv.haveTrn = true;
		}
		if( t ) FreeMem( t );
	}
	if( li.tint ){	// one of the six extra colors, over what the look wears
		if( const uchar* tt = HorrorLookTintTable( li ) ){
			for( int i = 0; i < 256; ++i ) Pv.trn[ i ] = tt[ Pv.haveTrn ? Pv.trn[ i ] : i ];
			Pv.haveTrn = true;
		}
	}
}

static void PvRender()
{
	unsigned int* px = MenuPreview_Pixels();
	if( !px || Pv.w <= 0 || Pv.h <= 0 ) return;
	const int W = Pv.w, H = Pv.h;
	// backdrop: dark and warm, lighter in the middle; opaque, it hides what the 8-bit dialog drew in this spot
	for( int y = 0; y < H; ++y ) for( int x = 0; x < W; ++x ){
		const int dx = ( x - W / 2 ) * 100 / ( W / 2 ), dy = ( y - H * 55 / 100 ) * 100 / ( H / 2 );
		int d = ( dx * dx + dy * dy ) / 100;							// 0 in the middle, ~100 at the edge
		if( d > 100 ) d = 100;
		const int r = 34 - d * 22 / 100, g = 24 - d * 16 / 100, b = 18 - d * 12 / 100;
		px[ y * W + x ] = 0xFF000000u | ( r << 16 ) | ( g << 8 ) | b;
	}
	if( !Pv.cl2 ) return;
	const int S = Pv.pitch * 2 <= W ? 2 : 1;
	const uchar* clip = Pv.cl2 + Pv.dirOfs[ ApprDir & 7 ];
	const int frames = *(const int*) clip;
	if( frames < 1 || Pv.frame >= frames ) Pv.frame = 0;
	const uint* tab = (const uint*) clip;
	const uint a = tab[ 1 + Pv.frame ], b = tab[ 2 + Pv.frame ];
	if( b <= a || b > Pv.size || Pv.dirOfs[ ApprDir & 7 ] + b > Pv.size ) return;
	const uchar* frame = clip + a;
	const int len = (int)( b - a );
	const int rleStart = *(const ushort*) frame;
	if( rleStart <= 0 || rleStart >= len ) return;
	// the pixels of a CL2 frame: runs from the bottom row up. > 190: that many (256 - n) pixels, each with its colour byte;
	// 128..190: (191 - n) pixels of the one colour byte that follows; below 128: that many transparent pixels.
	enum { MaxRows = 240, MaxPitch = 200, Clear = 0xFFFF };
	static unsigned short tmp[ MaxRows * MaxPitch ];
	const int pitch = Pv.pitch;
	const int cap = MaxRows * pitch;
	int count = 0;
	{	const uchar* p = frame + rleStart; const uchar* end = frame + len;
		for( int i = 0; i < cap; ++i ) tmp[i] = Clear;
		while( p < end ){
			const int c = *p++;
			if( c > 190 ){ int n = 256 - c; for( ; n > 0 && p < end; --n ){ if( count < cap ) tmp[ count ] = *p; ++count; ++p; } }
			else if( c > 127 ){ int n = 191 - c; if( p >= end ) break; const uchar v = *p++; for( ; n > 0; --n ){ if( count < cap ) tmp[ count ] = v; ++count; } }
			else count += c;
		}
	}
	int rows = ( count + pitch - 1 ) / pitch;
	if( rows < 1 ) return;
	if( rows > MaxRows ) rows = MaxRows;
	const int x0 = ( W - pitch * S ) / 2;
	const int y0 = H - rows * S - H / 12;							// feet a little above the bottom edge
	for( int i = 0; i < rows * pitch; ++i ){
		const unsigned short v = tmp[i];
		if( v == Clear ) continue;
		const int col = i % pitch, rowFromBottom = i / pitch;
		const int idx = Pv.haveTrn ? Pv.trn[ v ] : v;
		const unsigned int rgb = 0xFF000000u | ( TownPal[ idx*3 ] << 16 ) | ( TownPal[ idx*3 + 1 ] << 8 ) | TownPal[ idx*3 + 2 ];
		const int sy = y0 + ( rows - 1 - rowFromBottom ) * S;
		for( int dy = 0; dy < S; ++dy ) for( int dx = 0; dx < S; ++dx ){
			const int X = x0 + col * S + dx, Y = sy + dy;
			if( X >= 0 && X < W && Y >= 0 && Y < H ) px[ Y * W + X ] = rgb;
		}
	}
}

static void PvBegin( HWND parent )
{
	PvFree();
	HWND a = GetDlgItem( parent, ID_PLAYER_PORTRAIT ), b = GetDlgItem( parent, ID_CLASS_DESCRIPTION );
	RECT ra, rb;
	if( !a || !b || !GetWindowRect( a, &ra ) || !GetWindowRect( b, &rb ) ) return;
	const int w = max( ra.right, rb.right ) - min( ra.left, rb.left ), h = max( ra.bottom, rb.bottom ) - min( ra.top, rb.top );
	Pv.w = w * 3 / 2; Pv.h = h * 3 / 2;
	MenuPreview_Begin( a, b, Pv.w, Pv.h );
	PvLoad();
	PvRender();
	MenuPreview_Changed();
}

static void PvTick()
{
	if( !MenuPreview_Pixels() ) return;
	PvLoad();
	++Pv.frame;
	PvRender();
	MenuPreview_Changed();
}

static void ApprButtonTexts( HWND hdlg )
{
	char t[96];
	const int base = NewSaveInfo.LookSet ? NewSaveInfo.LookSet - 1 : NewSaveInfo.Class;
	sprintf( t, "%s: %s", LMenu( "Look" ), NewSaveInfo.LookSet ? HorrorLookSetName( NewSaveInfo.LookSet ) : LMenu( "As your class" ) );
	SetWindowTextA( GetDlgItem( hdlg, ID_APPEAR_LOOK ), t );
	sprintf( t, "%s: %s", LMenu( "Colors" ), NewSaveInfo.LookPal ? HorrorLookPaletteName( base, NewSaveInfo.LookPal - 1 ) : NewSaveInfo.LookSet ? LMenu( "Standard" ) : LMenu( "As your class" ) );
	SetWindowTextA( GetDlgItem( hdlg, ID_APPEAR_PALETTE ), t );
	static const char* armourNames[3] = { "Light", "Medium", "Heavy" };
	sprintf( t, "%s: %s", LMenu( "Armor" ), LMenu( armourNames[ ApprArmor ] ) );
	SetWindowTextA( GetDlgItem( hdlg, ID_APPEAR_ARMOR ), t );
	static const char* voiceNames[6] = { "Warrior", "Rogue", "Sorcerer", "Monk", "Savage", "Executioner" };
	const int voice = NewSaveInfo.LookMisc[0];
	const char* pack = HorrorVoicePackName( (uchar) voice );
	sprintf( t, "%s: %.24s", LMenu( "Voice" ), pack ? pack : (uint)( voice - 1 ) < 6u ? LMenu( voiceNames[ voice - 1 ] ) : LMenu( "As your class" ) );
	SetWindowTextA( GetDlgItem( hdlg, ID_APPEAR_VOICE ), t );
	SetWindowTextA( GetDlgItem( hdlg, ID_APPEAR_CONTINUE ), LMenu( "Continue" ) );
}

int __stdcall DialogSelectAppearance( HWND hdlg, unsigned int Msg, WPARAM wParam, LPARAM lParam )
{
	static int classElemList[] = { ID_CAPTION, 0 };
	static int buttons[] = { ID_APPEAR_CONTINUE, ID_APPEAR_LOOK, ID_APPEAR_PALETTE, ID_APPEAR_ARMOR, ID_APPEAR_VOICE, 0 };
	static int classElementList[] = { ID_OK_BUTTON, ID_CANCEL_BUTTON, 0 };
	static int startTicks = 0;

	int result = 0;
	bool needToCallDefDialogProc = true;
	XinputVirtualKeyboard();
	CheckEnter( Msg, wParam, lParam );
	switch( Msg ){
	case WM_INITDIALOG:
	{
		char tempBuf[32];
		LoadStringA( HInstance, NewHeroTitle(), tempBuf, 31 );
		if( GameLanguage != LANG_EN ){
			if( const char* t = NewHeroTitleText() ) strcpy( tempBuf, t );
		}
		SetWindowTextA( GetDlgItem( hdlg, ID_CAPTION ), LMenu( "Choose Appearance" ) );
		SetWindowTextA( GetDlgItem( hdlg, ID_OK_BUTTON ), LMenu( "OK" ) );
		SetWindowTextA( GetDlgItem( hdlg, ID_CANCEL_BUTTON ), LMenu( "Cancel" ) );
		WriteAndDrawDialogTitle( GetParent( hdlg ), tempBuf );
		SetWindowLongA( hdlg, GWL_USERDATA, (LONG) GetWindowLongA( GetParent( hdlg ), GWL_USERDATA ) );
		InitButtonListProc( hdlg, buttons );
		InitTextElemList( hdlg, classElemList, 5 );
		InitButtonListText( hdlg, classElementList, 4, 0 );
		InitButtonListText( hdlg, buttons, 2, 1 );
		InitSelectionAndLoadPentagram( "ui_art\\focus16.pcx" );
		ApprButtonTexts( hdlg );
		ResetButtonText( hdlg, buttons, 2, 1 );
		// the left panel belongs to the preview: nothing of the hero dialog's own text there
		ShowWindowList( GetParent( hdlg ), CharParamNameList, SW_HIDE );
		ShowWindowList( GetParent( hdlg ), CharParamValueList, SW_HIDE );
		ShowWindowList( GetParent( hdlg ), ClassDescriptionList, SW_HIDE );
		MenuPortrait_Clear();
		startTicks = 0;
		SDlgSetTimer( hdlg, 1, 55, 0 );
		needToCallDefDialogProc = false;
		result = 0;
		break;
	}
	case WM_DESTROY:
		MenuPreview_End();
		PvFree();
		DeletePentagram();
		DeleteElementListData( hdlg, buttons );
		DeleteElementListData( hdlg, classElementList );
		DeleteElementListData( hdlg, classElemList );
		WriteAndDrawDialogTitle( GetParent( hdlg ), 0 );
		break;

	case WM_COMMAND:
		if( HIWORD_IDA( wParam ) == BN_KILLFOCUS ){
			LeaveButton( hdlg, (HWND) lParam );
		}else if( HIWORD_IDA( wParam ) == BN_SETFOCUS ){
			SelectButton( (HWND) lParam );
			AnimateSelectionPentagram( hdlg, (HWND) lParam );
		}else if( HIWORD_IDA( wParam ) == BN_DOUBLECLICKED || (ushort) wParam == 1 ){
			PlaySoundTitleSelect();
			SDlgKillTimer( hdlg, 1 );
			SDlgEndDialog( hdlg, GetWindowLongA( GetFocus(), GWL_ID ) );
		}else if( (ushort) wParam == 2 ){
			PlaySoundTitleSelect();
			SDlgKillTimer( hdlg, 1 );
			SDlgEndDialog( hdlg, 2 );
		}
		break;
	case WM_LBUTTONDOWN:
	case WM_LBUTTONDBLCLK:
		if( CheckCursorOnButton( hdlg, GetDlgItem( hdlg, ID_OK_BUTTON ), (unsigned __int16) lParam, (unsigned int) lParam >> 16u ) ){
			PlaySoundTitleSelect();
			SDlgKillTimer( hdlg, 1 );
			SDlgEndDialog( hdlg, GetWindowLongA( GetFocus(), GWL_ID ) );
		}else if( CheckCursorOnButton( hdlg, GetDlgItem( hdlg, ID_CANCEL_BUTTON ), (unsigned __int16) lParam, (unsigned int) lParam >> 16u ) ){
			PlaySoundTitleSelect();
			SDlgKillTimer( hdlg, 1 );
			SDlgEndDialog( hdlg, 2 );
		}
		break;
	case WM_TIMER:
		AnimateSelectionPentagram( hdlg, GetFocus() );
		// the picture starts a few ticks after the dialog: the 8-bit art has to be on screen before the true-colour quad goes over it
		if( startTicks < 4 ){
			if( ++startTicks == 4 ) PvBegin( GetParent( hdlg ) );
		}else{
			PvTick();
		}
		needToCallDefDialogProc = false;
		result = 0;
		break;
	case WM_SYSKEYDOWN:
	case WM_SYSKEYUP:
		SendMessageA( SDrawGetFrameWindow( 0 ), Msg, wParam, lParam );
		break;
	default:
		break;
	}
	if( needToCallDefDialogProc ) result = SDlgDefDialogProc_( hdlg, Msg, wParam, lParam );
	return result;
}

// ---- the original banners of the Classic heroes ----
// ui_art\heros.pcx is Diablo's own: 180 wide, four pictures of 76 rows (Warrior, Rogue, Sorcerer, the three together); the Hellfire Monk's is added.
// hero_pix.pcx holds the mod's pictures in strips of 76 rows (the height of the portrait control: the window shows rows
// id * 76 ..; the pictures of the stock sheet change every 76 rows, which is how this was measured), so the originals are
// copied into a sheet with the same strip height, and their colours are matched to the palette of the menu (the sheet
// brings a few entries of its own). (Until 2026-12-01 the strip was taken to be 79 rows, so the second and every later
// picture was shown 3 rows lower per picture: the Rogue 3, the Sorcerer 6, the Monk 9.)
// The pixels (w * h bytes, AllocMem) and the 768-byte palette of an 8-bit PCX, read through the game's own file layer
// (ui_art\heros.pcx lives in DIABDAT.MPQ only; reading it here avoids depending on what Storm's SBmpLoadImage can see).
static uchar* DecodePcx8( const char* name, int& w, int& h, uchar* pal )
{
	uint size = 0;
	uchar* f = ReadWholeFile( name, size );
	w = h = 0;
	if( !f ) return 0;
	if( size < 128 + 769 || f[0] != 10 || f[2] != 1 || f[3] != 8 || f[65] != 1 || f[ size - 769 ] != 12 ){ FreeMem( f ); return 0; }
	w = *(ushort*)( f + 8 )  - *(ushort*)( f + 4 ) + 1;
	h = *(ushort*)( f + 10 ) - *(ushort*)( f + 6 ) + 1;
	const int bpl = *(ushort*)( f + 66 );
	if( w <= 0 || h <= 0 || w > 4096 || h > 4096 || bpl < w ){ FreeMem( f ); w = h = 0; return 0; }
	memcpy( pal, f + size - 768, 768 );
	uchar* px = (uchar*) AllocMem( w * h );
	uint pos = 128;
	const uint end = size - 769;
	for( int y = 0; y < h; ++y ){
		int x = 0;
		while( x < bpl ){
			if( pos >= end ){ FreeMem( px ); FreeMem( f ); w = h = 0; return 0; }
			uchar b = f[ pos++ ];
			int n = 1;
			if( ( b & 0xC0 ) == 0xC0 ){
				n = b & 0x3F;
				if( pos >= end ){ FreeMem( px ); FreeMem( f ); w = h = 0; return 0; }
				b = f[ pos++ ];
			}
			for( ; n > 0 && x < bpl; --n, ++x ) if( x < w ) px[ y * w + x ] = b;
		}
	}
	FreeMem( f );
	return px;
}

// the colours of an image palette matched to the menu's: the same colour keeps its index, the others get the nearest one
static void MakePaletteLut( const uchar* pal, const uchar* menu, uchar* lut )
{
	for( int i = 0; i < 256; ++i ){
		if( pal[ i * 3 ] == menu[ i * 3 ] && pal[ i * 3 + 1 ] == menu[ i * 3 + 1 ] && pal[ i * 3 + 2 ] == menu[ i * 3 + 2 ] ){
			lut[ i ] = (uchar) i;
			continue;
		}
		int best = 0, bestD = 0x7FFFFFFF;
		for( int j = 0; j < 256; ++j ){
			const int dr = pal[ i * 3 ] - menu[ j * 3 ], dg = pal[ i * 3 + 1 ] - menu[ j * 3 + 1 ], db = pal[ i * 3 + 2 ] - menu[ j * 3 + 2 ];
			const int d = dr * dr * 3 + dg * dg * 4 + db * db * 2;
			if( d < bestD ){ bestD = d; best = j; }
		}
		lut[ i ] = (uchar) best;
	}
}

#include "HorrorMonkBanner.h"

// cls: 0 Warrior, 1 Rogue, 2 Sorcerer (ui_art\\heros.pcx of DIABDAT.MPQ), 3 the Hellfire Monk (HorrorMonkBanner.h)
bool HorrorClassicBanner( int cls, Portrait& out )
{
	static Pcx sheet( "ui_art\\heros.pcx" );
	static int state = 0;	// 0 not tried, 1 ready, 2 not there
	enum { W = 180, SRC_H = 76, STRIP = 76, COUNT = 4 };	// STRIP: the height of the portrait control
	if( (uint) cls >= COUNT ) return false;
	if( !state ){
		state = 2;
		int w = 0, h = 0, mw = 0, mh = 0;
		uchar pal[ 768 ], menu[ 768 ];
		uchar* src = DecodePcx8( "ui_art\\heros.pcx", w, h, pal );
		uchar* bg  = DecodePcx8( "ui_art\\selhero.pcx", mw, mh, menu );
		if( src && bg && w == W && h >= 3 * SRC_H ){
			uchar lut[ 256 ], lutMonk[ 256 ];
			MakePaletteLut( pal, menu, lut );
			MakePaletteLut( HorrorMonkBannerPalette, menu, lutMonk );
			uchar* dst = (uchar*) SMemAlloc( W * COUNT * STRIP, __FILE__, __LINE__, 0 );	// SMemAlloc: the Pcx frees its data with SMemFree
			if( dst ){
				for( int k = 0; k < COUNT; ++k ){
					for( int r = 0; r < STRIP; ++r ){
						const int row = r < SRC_H ? r : SRC_H - 1;	// (no spare rows while STRIP == SRC_H)
						const uchar* sp = k < 3 ? src + ( k * SRC_H + row ) * W : HorrorMonkBannerPixels + row * W;
						const uchar* t = k < 3 ? lut : lutMonk;
						uchar* dp = dst + ( k * STRIP + r ) * W;
						for( int x = 0; x < W; ++x ) dp[ x ] = t[ sp[ x ] ];
					}
				}
				sheet.data = dst;
				sheet.size.cx = W;
				sheet.size.cy = COUNT * STRIP;
				state = 1;
			}
		}
		if( src ) FreeMem( src );
		if( bg )  FreeMem( bg );
	}
	if( state != 1 ) return false;
	out = sheet[ cls ];
	return true;
}

// A hero made through "Classic >" (or set up the same way by hand): a plain Warrior / Archer / Mage / Monk in the original colours.
bool HorrorIsClassicHero( const CharSaveInfo* saveInfo )
{
	static const uchar plain[4] = { PSC_WARRIOR_WARRIOR, PSC_ARCHER_ARCHER, PSC_MAGE_MAGE, PSC_MONK_MONK };
	return saveInfo && saveInfo->Class <= PC_3_MONK && saveInfo->SubClass == plain[ saveInfo->Class ]
		&& !saveInfo->LookSet && saveInfo->LookPal && saveInfo->LookPal == HorrorLookPaletteCount( saveInfo->Class );
}


// ===================================================================================================================
// THE VOICE: Player::lookMisc[0] (saved with the hero, sent to the other players): 0 = the voice of the hero's own class,
// 1 Warrior, 2 Rogue, 3 Sorcerer, 4 Monk. The game picks a voice line by the hero's class in some three hundred places; they
// all end in PlayGlobalSound / PlayLocalSound (Engine.cpp), which ask HorrorVoiceRemap for the same line in the chosen set.
// The four sets (Sfx\Warrior\WariorNN.wav, Sfx\Rogue\RogueNN.wav, Sfx\Sorceror\MageNN.wav, Sfx\Monk\MonkNN.wav) number their
// lines alike, so the line is found by its file name. A line the chosen set does not have stays as it was.
// ===================================================================================================================
enum { VS_WAR, VS_ROG, VS_SOR, VS_MONK, VS_COUNT };
static const char* const VoiceFolder[ VS_COUNT ] = { "sfx\\warrior\\warior", "sfx\\rogue\\rogue", "sfx\\sorceror\\mage", "sfx\\monk\\monk" };

// which voice set a sound belongs to (-1: none) and the rest of its file name ("69.wav")
static int VoiceSplit( int soundIndex, std::string& stem )
{
	if( (uint) soundIndex >= S_COUNT || !Sounds[ soundIndex ].name[0] ) return -1;
	char name[ 48 ];
	int i = 0;
	for( ; i < 47 && Sounds[ soundIndex ].name[ i ]; ++i ) name[ i ] = (char) tolower( (uchar) Sounds[ soundIndex ].name[ i ] );
	name[ i ] = 0;
	for( int v = 0; v < VS_COUNT; ++v ){
		const size_t n = strlen( VoiceFolder[ v ] );
		if( !strncmp( name, VoiceFolder[ v ], n ) ){ stem = name + n; return v; }
	}
	return -1;
}

static int OwnVoice( int classId )
{
	switch( classId ){
	case PC_1_ARCHER:
	case PC_4_ROGUE:	return VS_ROG;
	case PC_2_MAGE:		return VS_SOR;
	case PC_3_MONK:		return VS_MONK;
	}
	return VS_WAR;		// Warrior, Savage
}

// the class whose sound set the game has to load for this hero (LoadClassSoundEffect): the chosen voice's, or the hero's own
// The class whose OWN sounds (fury shout, death cry, what is said on entering a new area) a hero makes: the hero's class, unless the
// Savage or the Executioner voice was chosen (Savage and Executioner sounds are no numbered lines, so the class tables pick them).
PLAYER_FULL_CLASS HorrorVoiceKin( const Player& player )
{
	if( player.lookMisc[0] == 5 ) return PFC_SAVAGE;
	if( player.lookMisc[0] == 6 ) return PFC_EXECUTIONER;
	return player.fullClassId;
}

int HorrorVoiceClass( int classId, int voice )
{
	switch( voice ){
	case 5:
	case 6: return PC_0_WARRIOR;	// the Savage and the Executioner speak with the Warrior's lines
	case 1: return PC_0_WARRIOR;
	case 2: return PC_1_ARCHER;
	case 3: return PC_2_MAGE;
	case 4: return PC_3_MONK;
	}
	return classId;
}

int HorrorVoiceRemap( int soundIndex, int speaker )
{
	if( (uint) speaker >= PlayersMax_4 ) return soundIndex;
	int voice = Players[ speaker ].lookMisc[0];
	if( voice == 5 || voice == 6 ) voice = 1;	// Savage, Executioner: the Warrior's lines
	if( voice < 1 || voice > VS_COUNT ) return soundIndex;
	std::string stem;
	const int from = VoiceSplit( soundIndex, stem );
	if( from < 0 || from == voice - 1 ) return soundIndex;
	static std::map< std::string, int > lines[ VS_COUNT ];
	static bool built = false;
	if( !built ){
		built = true;
		for( int i = 0; i < S_COUNT; ++i ){
			std::string st;
			const int v = VoiceSplit( i, st );
			if( v >= 0 ) lines[ v ].insert( std::make_pair( st, i ) );
		}
	}
	const std::map< std::string, int >::const_iterator it = lines[ voice - 1 ].find( stem );
	if( it == lines[ voice - 1 ].end() ) return soundIndex;
	static int logged = 0;
	if( logged < 12 ){ ++logged; HorrorLog( "voice: %s -> %s", Sounds[ soundIndex ].name, Sounds[ it->second ].name ); }	// the first few, so a test can see it work
	return it->second;
}

// a grunt of the chosen voice (0 = the voice of the class) for the appearance screen
void HorrorVoiceSample( int voice, int classId )
{
	if( !IsDirectSoundAllocated || !IsSoundEnable ) return;
	if( HorrorVoicePackSample( (uchar) voice ) ) return;
	static const int grunt[ VS_COUNT ] = { S_798_WAR_69, S_689_ROG_69, S_586_SOR_69, S_906_MONK_69 };
	const int set = (uint)( voice - 1 ) < (uint) VS_COUNT ? voice - 1 : OwnVoice( classId );
	int index = grunt[ set ] + rand() % 2;
	if( voice == 5 ) index = S_1201 + rand() % 2;	// a Savage's yell
	if( voice == 6 ) index = S_1176;				// the Executioner's roar
	if( !HorrorFileExists( Sounds[ index ].name ) ) return;		// a set the game folder does not have: silence, not an error
	if( !Sounds[ index ].buffer ) LoadSound( Sounds[ index ] );
	if( Sounds[ index ].buffer ) PlaySoundFile( index );
}
