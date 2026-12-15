#include "stdafx.h"

// ===================================================================================================================
// (horror) VOICE PACKS -- voices of your own for the heroes, from loose .ogg files in the game folder:
//     voiceover\<name>\13_whatever.ogg
// The number (and letter: 14B) at the start of a file name says which line it replaces: the numbers of the game's own hero
// lines (VOICELINES.md). A line a pack does not have stays the hero's own. Every folder with at least one such file is one
// more choice on the Voice button of the appearance screen. The hero file keeps the choice as one byte made from the
// folder's name (Player::lookMisc[0]), so adding another pack does not move it, and the other players of a game hear a pack
// if they have a folder of the same name.
// ===================================================================================================================

namespace {

enum { FIRST_PACK_CODE = 7 };	// lookMisc[0]: 0..6 are the game's own choices (HorrorLook.cpp)

struct Line { std::string path; IDirectSoundBuffer* buffer = nullptr; bool bad = false; };
struct Pack { std::string name; uchar code = 0; std::map< std::string, Line > lines; };

std::vector< Pack > Packs;
bool Scanned = false;
IDirectSoundBuffer* SoloBuffer = nullptr;	// the long line (a book read aloud) that is playing, if it is a pack's

// "14B_no_room_2.ogg" -> "14b", "08.ogg" -> "8"; "" when the name does not start with a number or is not an .ogg
std::string LineIdOfFile( const char* name )
{
	const size_t length = strlen( name );
	if( length < 5 || _stricmp( name + length - 4, ".ogg" ) ) return "";
	const char* p = name;
	while( *p == '0' && isdigit( (uchar) p[1] ) ) ++p;
	std::string id;
	while( isdigit( (uchar) *p ) ) id += *p++;
	if( id.empty() ) return "";
	while( isalpha( (uchar) *p ) ) id += (char) tolower( (uchar) *p++ );
	return *p == '_' || *p == '.' || *p == ' ' || *p == '-' ? id : "";
}

// "Sfx\Warrior\Wario14b.wav" -> "14b"; "" when the sound is not a numbered line of one of the four voices
std::string LineIdOfSound( const char* name )
{
	static const char* const folders[] = { "sfx\\warrior\\", "sfx\\rogue\\", "sfx\\sorceror\\", "sfx\\monk\\" };
	for( const char* folder : folders ){
		if( _strnicmp( name, folder, strlen( folder ) ) ) continue;
		const char* p = name + strlen( folder );
		while( *p && !isdigit( (uchar) *p ) ) ++p;
		while( *p == '0' && isdigit( (uchar) p[1] ) ) ++p;
		std::string id;
		while( isdigit( (uchar) *p ) ) id += *p++;
		if( id.empty() ) return "";
		while( isalpha( (uchar) *p ) ) id += (char) tolower( (uchar) *p++ );
		return *p == '.' ? id : "";
	}
	return "";
}

uchar PackCode( const std::string& name )
{
	uint hash = 2166136261u;
	for( char c : name ) hash = ( hash ^ (uchar) tolower( (uchar) c ) ) * 16777619u;
	return (uchar)( FIRST_PACK_CODE + hash % ( 256 - FIRST_PACK_CODE ) );
}

// the packs in the game folder, looked for once
void Scan()
{
	if( Scanned ) return;
	Scanned = true;
	WIN32_FIND_DATAA folderData;
	HANDLE folders = FindFirstFileA( "voiceover\\*", &folderData );
	if( folders == INVALID_HANDLE_VALUE ) return;
	std::vector< Pack > found;
	do{
		if( !( folderData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY ) || folderData.cFileName[0] == '.' ) continue;
		if( !_stricmp( folderData.cFileName, "reference" ) ) continue;	// the game's own lines, kept to listen to
		Pack pack;
		pack.name = folderData.cFileName;
		pack.code = PackCode( pack.name );
		const std::string folder = "voiceover\\" + pack.name + "\\";
		WIN32_FIND_DATAA fileData;
		HANDLE files = FindFirstFileA( ( folder + "*.ogg" ).c_str(), &fileData );
		if( files == INVALID_HANDLE_VALUE ) continue;
		do{
			if( fileData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY ) continue;
			const std::string id = LineIdOfFile( fileData.cFileName );
			if( !id.empty() ) pack.lines[ id ].path = folder + fileData.cFileName;
		}while( FindNextFileA( files, &fileData ) );
		FindClose( files );
		if( !pack.lines.empty() ) found.push_back( std::move( pack ) );
	}while( FindNextFileA( folders, &folderData ) );
	FindClose( folders );

	std::sort( found.begin(), found.end(), []( const Pack& a, const Pack& b ){ return _stricmp( a.name.c_str(), b.name.c_str() ) < 0; } );
	for( Pack& pack : found ){
		bool taken = false;
		for( const Pack& other : Packs ) if( other.code == pack.code ) taken = true;
		if( taken ){ HorrorLog( "voice pack %s: its number is taken by another pack, give the folder another name", pack.name.c_str() ); continue; }
		HorrorLog( "voice pack %s: %i lines", pack.name.c_str(), (int) pack.lines.size() );
		Packs.push_back( std::move( pack ) );
	}
}

Pack* FindPack( uchar code )
{
	if( code < FIRST_PACK_CODE ) return nullptr;
	Scan();
	for( Pack& pack : Packs ) if( pack.code == code ) return &pack;
	return nullptr;
}

// the line's sound, read on first use. A file that cannot be read is not tried again
bool Load( Line& line )
{
	if( line.buffer ) return true;
	if( line.bad || !DirectSoundPtr ) return false;
	line.bad = true;
	HANDLE file;
	if( !File_Open( line.path.c_str(), &file, ONE_TRY ) ){
		HorrorLog( "voice pack: cannot open %s", line.path.c_str() );
		return false;
	}
	WAVEFORMATEX format = {};
	uint size = 0;
	char* pcm = CreateFilePlayCTX_Ogg( file, &format, &size );
	File_Close( file );
	DSBUFFERDESC description = {};
	description.dwSize = sizeof( DSBUFFERDESC );
	description.dwBufferBytes = size;
	description.lpwfxFormat = &format;
	description.dwFlags = DSBCAPS_CTRLVOLUME | DSBCAPS_CTRLPAN | DSBCAPS_STATIC | ( BackgroundSound ? DSBCAPS_GLOBALFOCUS : 0 );
	void* first = nullptr, * second = nullptr;
	DWORD firstBytes = 0, secondBytes = 0;
	if( pcm && size && DirectSoundPtr->CreateSoundBuffer( &description, &line.buffer, nullptr ) == DS_OK
		&& line.buffer->Lock( 0, size, &first, &firstBytes, &second, &secondBytes, 0 ) == DS_OK ){
		memcpy( first, pcm, min( (uint) firstBytes, size ) );
		line.buffer->Unlock( first, firstBytes, second, secondBytes );
		line.bad = false;
	}else{
		if( line.buffer ) ReleaseZero( line.buffer );
		HorrorLog( "voice pack: %s is not a sound the game can play (Ogg Vorbis, mono or stereo)", line.path.c_str() );
	}
	if( pcm ) FreeMem( pcm );
	return !line.bad;
}

// false = the line could not be loaded
bool Play( Line& line, int volume, int pan )
{
	if( !Load( line ) ) return false;
	DWORD status = 0;
	if( line.buffer->GetStatus( &status ) == DS_OK && ( status & DSBSTATUS_PLAYING ) ) return true;	// being said already
	line.buffer->SetVolume( HorrorVoiceLoudness( min( volume, 0 ) ) );
	line.buffer->SetPan( pan );
	line.buffer->SetCurrentPosition( 0 );
	if( line.buffer->Play( 0, 0, 0 ) == DSERR_BUFFERLOST ) ReleaseZero( line.buffer );	// read again the next time
	return true;
}

} // namespace

// Before a sound is played (Engine.cpp): true = it was a hero's line and the speaker's voice pack said it (or nothing is to be heard)
bool HorrorVoicePackPlay( int soundIndex, int speaker, int isLocal, int row, int col )
{
	if( (uint) speaker >= PlayersMax_4 || (uint) soundIndex >= S_COUNT ) return false;
	Pack* pack = FindPack( Players[ speaker ].lookMisc[0] );
	if( !pack ) return false;
	const auto line = pack->lines.find( LineIdOfSound( Sounds[ soundIndex ].name ) );
	if( line == pack->lines.end() ) return false;
	// what is asked of any sound (LoadAndPlaySoundFile)
	if( Players[ CurrentPlayerIndex ].SomeSoundMuteDelay && MaxCountOfPlayersInGame != 1 ) return true;
	if( !IsDirectSoundAllocated || !IsSoundEnable || gbBufferMsgs != BUFFER_OFF ) return true;
	int range = 0, angle = 0;
	if( isLocal && !SoundPos( row, col, range, angle ) ) return true;
	const int volume = SoundVolume + range;
	if( volume < VOL_MIN ) return true;
	const bool solo = ( Sounds[ soundIndex ].flag & SF_1_SOLO ) != 0;
	if( solo ) StopSpeech();	// one long line at a time, a pack's too
	if( !Play( line->second, volume, angle ) ) return false;
	if( solo ) SoloBuffer = line->second.buffer;
	return true;
}

void HorrorVoicePackStopSolo()
{
	if( SoloBuffer ) SoloBuffer->Stop();
	SoloBuffer = nullptr;
}

void HorrorVoicePackStop()
{
	HorrorVoicePackStopSolo();
	for( Pack& pack : Packs ) for( auto& line : pack.lines ) if( line.second.buffer ) line.second.buffer->Stop();
}

// before the sound device goes; the packs themselves are kept
void HorrorVoicePackFree()
{
	SoloBuffer = nullptr;
	for( Pack& pack : Packs ) for( auto& line : pack.lines ) if( line.second.buffer ){
		line.second.buffer->Stop();
		ReleaseZero( line.second.buffer );
	}
}

// the Voice button: the class's own, the six of the game, then the packs
uchar HorrorVoiceNext( uchar voice )
{
	Scan();
	if( voice + 1 < FIRST_PACK_CODE ) return voice + 1;
	if( Packs.empty() ) return 0;
	if( voice < FIRST_PACK_CODE ) return Packs.front().code;
	for( size_t i = 0; i + 1 < Packs.size(); ++i ) if( Packs[ i ].code == voice ) return Packs[ i + 1 ].code;
	return 0;
}

const char* HorrorVoicePackName( uchar voice )
{
	const Pack* pack = FindPack( voice );
	return pack ? pack->name.c_str() : nullptr;
}

// a grunt of the pack (or its first line) for the appearance screen
bool HorrorVoicePackSample( uchar voice )
{
	Pack* pack = FindPack( voice );
	if( !pack || !IsDirectSoundAllocated || !IsSoundEnable ) return false;
	auto line = pack->lines.find( "69" );
	if( line == pack->lines.end() ) line = pack->lines.begin();
	return Play( line->second, SoundVolume, 0 );
}
