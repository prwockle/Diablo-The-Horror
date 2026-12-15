#include "stdafx.h"
#include <math.h>
#include <map>
#include <string>
#include <vector>

// ===================================================================================================================
// (horror) SOUND: footsteps, where the music plays, ambient tracks, the reverb of the dungeon, creatures heard from afar
//
// FOOTSTEPS. The game's footsteps are a switch (config PlayerRunningSounds) that reads as OFF when the key is not in config.ini.
// With the switch off, HorrorFootsteps > 0 plays the footstep of the original game (sfx\misc\walk1.wav; snow and the heavy steps
// of the super mutant keep their own sound) at that many percent of its loudness.
//
// MUSIC (HorrorMusicHere, asked by PlayMusic). It means that the end is near: only the last HorrorMusicFloors floors of each
// area have it, and the lair of Lazarus. Every other floor and side area has the ambience alone. The town theme is for the start
// of a game (HorrorTownThemeOnce): it plays once when a new or saved game begins in town, and not on later visits.
//
// AMBIENT TRACKS. Where no music plays, a file for the place in the game folder is heard: ambient\<area>.ogg (town, cathedral,
// catacombs, caves, hell, nest, crypt), or ambient\level<NN>.ogg for one floor (level07.ogg = the first catacomb floor). It
// loops, fades in, and fades out when music begins or you walk into a place with another track. If a gap between two plays of
// the music is set (HorrorMusicGapSeconds), it fills that too. It follows the MUSIC volume (times HorrorAmbientVolume %).
// The game's own ambient loops are untouched and play underneath.
//
// THE ROOM AROUND YOU (HorrorRoomWet, HorrorRoomDry, as the wet and dry of a mixing desk). Under a roof (every level but the
// town) each sound the game plays, and each spoken line, gets an echo: a second buffer holding only the reverb, played beside it
// (wet). The sound itself is turned down so that it sits back in that echo (dry); nothing else about it changes. An echo is
// worked out the first time its sound is heard and kept (up to 24 MB, the longest unused dropped first). Not the menu's clicks,
// not music or the ambient loops, and not a hero's own voice: that has no echo anywhere and is played at HorrorVoiceVolume % of
// its loudness instead, in town too.
//
// CREATURES FROM AFAR. All monsters of a level exist from the moment you enter it. Every HorrorLurkSounds seconds (on average) one
// of those that are far from you (9 tiles or more, not a boss) is heard: one of its own calls (its attack or special sound,
// never the sound of being hit or dying), quiet, to the side it is on, and mostly the echo of a large stone hall: the farther
// away it is, the longer, duller and less direct. The
// reverb is computed here, from the sound as the game loaded it, the first time it is needed; no extra files. This is only
// sound, on this computer: it uses rand(), never the game's random numbers.
// ===================================================================================================================

// the attenuation of 'percent' of full loudness, in DirectSound's hundredths of a decibel
static int PercentToVolume( int percent )
{
	if( percent <= 0 ) return -10000;
	return (int)( 2000.0 * log10( percent / 100.0 ) );
}

// ---------------------------------------------------------------- footsteps
void HorrorPlayFootstep( int soundIndex, int row, int col )
{
	if( !IsDirectSoundAllocated || !IsSoundEnable || gbBufferMsgs != BUFFER_OFF ) return;
	Sound& sound = Sounds[ soundIndex ];
	if( !sound.buffer ) LoadSound( sound );
	int range = 0, angle = 0;
	if( !sound.buffer || !SoundPos( row, col, range, angle ) ) return;
	sound.lastPlayTime = 0;		// steps follow each other quickly
	PlaySound( sound, range + PercentToVolume( HorrorFootsteps ), angle );
}

// ---------------------------------------------------------------- where the music plays
static bool ThemeDue = false;		// this level is the one a game begins on

void HorrorMusicLevel( bool gameStarts )
{
	ThemeDue = gameStarts;
}

bool HorrorMusicHere( bool& loop )
{
	if( Dungeon == DUN_0_TOWN ){
		if( !HorrorTownThemeOnce ) return true;
		loop = false;
		return ThemeDue;
	}
	if( HorrorMusicFloors <= 0 ) return true;
	return Dungeon == DUN_29_ARCHBISHOP_LAZARUS_LAIR || HorrorIsLateFloor( (DUNGEON) Dungeon, HorrorMusicFloors );
}

// ---------------------------------------------------------------- ambient tracks where there is no music
static bool  AmbPlaying = false;
static int   AmbVolume = 0;
static char  AmbName[ 64 ] = "";	// the track that is playing
static DWORD AmbFreeAt = 0;			// when a track that was sent away has faded out, 0 = none is fading
static int   AmbPlace = -1;			// the floor AmbientFileHere has looked for

static bool FileInGameFolder( const char* name )
{
	if( FILE* f = fopen( name, "rb" ) ){ fclose( f ); return true; }
	return false;
}

void HorrorAmbientStop()
{
	OggStream_Stop( OGGCH_GAP );
	AmbPlaying = false;
	AmbFreeAt = 0;
	AmbPlace = -1;
}

// the file for the floor you are on, "" if there is none (looked for once per floor)
static const char* AmbientFileHere()
{
	static char name[ 64 ];
	if( AmbPlace != (int)(DUNGEON) Dungeon ){
		AmbPlace = (int)(DUNGEON) Dungeon;
		static const char* const areas[] = { "town", "cathedral", "catacombs", "caves", "hell", "crypt", "nest" };
		const int type = Dungeon->graphType;	// town, church, catacomb, cave, hell, crypt, abyss
		sprintf( name, "ambient\\level%02i.ogg", HorrorFloorNumber( (DUNGEON) Dungeon ) );
		if( !FileInGameFolder( name ) ){
			name[ 0 ] = 0;
			if( (uint) type < countof( areas ) ){
				sprintf( name, "ambient\\%s.ogg", areas[ type ] );
				if( !FileInGameFolder( name ) ) name[ 0 ] = 0;
			}
		}
	}
	return name;
}

static void HorrorAmbientTick()
{
	const int gap = OggStream_GapSecondsLeft( OGGCH_MUSIC );	// seconds of a gap between two plays still to go
	const bool noMusic = gap ? gap > ( AmbPlaying ? 5 : 8 ) : !OggStream_Sounding( OGGCH_MUSIC ) && !MusicFile;
	const char* name = noMusic && IsMusicEnabled && HorrorAmbientVolume > 0 ? AmbientFileHere() : "";
	const int volume = max( (int) DSBVOLUME_MIN, min( 0, MusicVolume + PercentToVolume( HorrorAmbientVolume ) ) );
	if( AmbPlaying && strcmp( name, AmbName ) ){		// music begins, or this place has another track
		OggStream_FadeAway( OGGCH_GAP, 4000 );
		AmbPlaying = false;
		AmbFreeAt = GetTickCount() + 4200;
	}
	if( AmbPlaying ){
		if( volume != AmbVolume ){
			AmbVolume = volume;
			OggStream_SetVolume( OGGCH_GAP, volume );
		}
		return;
	}
	if( AmbFreeAt && (int)( GetTickCount() - AmbFreeAt ) < 0 ) return;	// one channel: the old track goes first
	AmbFreeAt = 0;
	static char failed[ 64 ] = "";		// a file that would not play is not tried every tick
	if( !name[ 0 ] || !strcmp( name, failed ) ) return;
	strcpy( AmbName, name );
	AmbPlaying = OggStream_Play( OGGCH_GAP, AmbName, true, volume, 5000 );
	AmbVolume = volume;
	if( !AmbPlaying ) strcpy( failed, name );
}

// ---------------------------------------------------------------- from sound buffers and files, and back
// an all-pass filter: spreads a sound out in time without changing its colour
static void AllPass( std::vector<float>& signal, int rate, float ms )
{
	std::vector<float> line( (size_t)( rate * ms / 1000.0f ) + 1, 0.0f );
	for( size_t i = 0, p = 0; i < signal.size(); ++i ){
		const float delayed = line[ p ];
		const float x = signal[ i ];
		const float y = delayed - 0.65f * x;
		line[ p ] = x + 0.65f * y;
		signal[ i ] = y;
		if( ++p == line.size() ) p = 0;
	}
}

// PCM of 8 or 16 bits, mono or stereo, as one channel of -1 .. 1
static bool MonoFrom( const void* data, size_t bytes, int channels, int bits, std::vector<float>& out )
{
	if( ( channels != 1 && channels != 2 ) || ( bits != 8 && bits != 16 ) ) return false;
	out.resize( bytes / ( channels * bits / 8 ) );
	for( size_t i = 0; i < out.size(); ++i ){
		float v = 0.0f;
		for( int c = 0; c < channels; ++c ){
			v += bits == 16 ? ( (const short*) data )[ i * channels + c ] / 32768.0f : ( ( (const uchar*) data )[ i * channels + c ] - 128 ) / 128.0f;
		}
		out[ i ] = v / channels;
	}
	return !out.empty();
}

// a loaded sound, as the game holds it
static bool ReadSound( Sound& sound, size_t maxBytes, std::vector<float>& out )
{
	if( !sound.buffer || !sound.size || sound.size > maxBytes || sound.WAVEFORMAT.nSamplesPerSec < 4000 ) return false;
	void* p1 = nullptr; void* p2 = nullptr;
	DWORD n1 = 0, n2 = 0;
	if( sound.buffer->Lock( 0, sound.size, &p1, &n1, &p2, &n2, 0 ) != DS_OK ) return false;
	const bool ok = MonoFrom( p1, n1, sound.WAVEFORMAT.nChannels, sound.WAVEFORMAT.wBitsPerSample, out );
	sound.buffer->Unlock( p1, n1, p2, n2 );
	return ok;
}

// the samples of a WAV file in memory (plain PCM only)
static bool ReadWav( const uchar* data, size_t size, std::vector<float>& out, int& rate )
{
	if( size < 44 || memcmp( data, "RIFF", 4 ) || memcmp( data + 8, "WAVE", 4 ) ) return false;
	int format = 0, channels = 0, bits = 0;
	for( size_t at = 12; at + 8 <= size; ){
		DWORD length = 0;
		memcpy( &length, data + at + 4, 4 );
		if( length > size - at - 8 ) length = (DWORD)( size - at - 8 );
		const uchar* body = data + at + 8;
		if( !memcmp( data + at, "fmt ", 4 ) && length >= 16 ){
			WORD tag, count, depth; DWORD perSecond;
			memcpy( &tag, body, 2 ); memcpy( &count, body + 2, 2 ); memcpy( &perSecond, body + 4, 4 ); memcpy( &depth, body + 14, 2 );
			format = tag; channels = count; rate = (int) perSecond; bits = depth;
		}else if( !memcmp( data + at, "data", 4 ) ){
			return format == WAVE_FORMAT_PCM && rate >= 4000 && MonoFrom( body, length, channels, bits, out );
		}
		at += 8 + length + ( length & 1 );
	}
	return false;
}

// a sound buffer holding 'samples' (stereo, left and right in turn)
static IDirectSoundBuffer* StereoBuffer( const std::vector<float>& samples, int rate )
{
	WAVEFORMATEX wf;
	memset( &wf, 0, sizeof( wf ) );
	wf.wFormatTag = WAVE_FORMAT_PCM; wf.nChannels = 2; wf.wBitsPerSample = 16; wf.nSamplesPerSec = rate;
	wf.nBlockAlign = 4; wf.nAvgBytesPerSec = rate * 4;
	DSBUFFERDESC desc;
	memset( &desc, 0, sizeof( desc ) );
	desc.dwSize = sizeof( desc );
	desc.dwBufferBytes = (DWORD)( samples.size() * 2 );
	desc.lpwfxFormat = &wf;
	desc.dwFlags = DSBCAPS_CTRLVOLUME | DSBCAPS_CTRLPAN | DSBCAPS_STATIC;
	if( BackgroundSound ) desc.dwFlags |= DSBCAPS_GLOBALFOCUS;
	IDirectSoundBuffer* buffer = nullptr;
	if( DirectSoundPtr->CreateSoundBuffer( &desc, &buffer, nullptr ) != DS_OK || !buffer ) return nullptr;
	void* p1 = nullptr; void* p2 = nullptr;
	DWORD n1 = 0, n2 = 0;
	if( buffer->Lock( 0, desc.dwBufferBytes, &p1, &n1, &p2, &n2, 0 ) != DS_OK ){ buffer->Release(); return nullptr; }
	short* to = (short*) p1;
	for( size_t i = 0; i < samples.size() && i * 2 < n1; ++i ){
		float v = samples[ i ];
		if( v > 1.0f ) v = 1.0f; else if( v < -1.0f ) v = -1.0f;
		to[ i ] = (short)( v * 32767.0f );
	}
	buffer->Unlock( p1, n1, p2, n2 );
	return buffer;
}

// ---------------------------------------------------------------- the room around you
// Only the echo of a stone room close around you (the sound itself is played by the game as ever): after a short pause a few
// reflections off the walls, then a soft tail that gets duller as it dies away. Left and right meet different walls. At
// strength 1 the echo carries as much energy as the sound; its loudest peaks are rounded off where they would clip. 'out' is
// stereo, left and right in turn.
static void RoomEcho( const std::vector<float>& in, int rate, float strength, std::vector<float>& out )
{
	static const float SECONDS = 1.6f;		// until the tail has died away (-60 dB)
	static const float PAUSE_MS = 12.0f;
	static const float tapMs  [ 2 ][ 4 ] = { { 7.9f, 17.3f, 26.9f, 38.3f }, { 11.3f, 21.7f, 31.1f, 43.9f } };
	static const float tapGain[ 4 ] = { 0.45f, 0.32f, 0.24f, 0.17f };
	static const float combMs [ 2 ][ 6 ] = { { 29.7f, 37.1f, 41.1f, 43.7f, 50.3f, 56.9f }, { 31.9f, 35.3f, 39.7f, 46.1f, 52.7f, 59.3f } };

	const size_t n = in.size() + (size_t)( rate * SECONDS );
	const size_t pause = (size_t)( rate * PAUSE_MS / 1000.0f );
	std::vector<float> src( n, 0.0f );		// what comes back from the walls: late, and without the highest tones
	const float a = (float) exp( -6.2831853 * 3200.0 / rate );
	float low = 0.0f;
	for( size_t i = pause; i < n; ++i ){
		low = ( i - pause < in.size() ? in[ i - pause ] : 0.0f ) * ( 1.0f - a ) + low * a;
		src[ i ] = low;
	}
	out.assign( n * 2, 0.0f );
	for( int side = 0; side < 2; ++side ){
		std::vector<float> echo( n, 0.0f );
		for( int c = 0; c < 6; ++c ){
			std::vector<float> line( (size_t)( rate * combMs[ side ][ c ] / 1000.0f ) + 1, 0.0f );
			const float feedback = (float) pow( 10.0, -3.0 * ( combMs[ side ][ c ] / 1000.0 ) / SECONDS );
			float damped = 0.0f;
			for( size_t i = 0, p = 0; i < n; ++i ){
				const float y = line[ p ];
				damped = y * 0.55f + damped * 0.45f;
				line[ p ] = src[ i ] + damped * feedback;
				echo[ i ] += y * ( 1.0f / 6.0f );
				if( ++p == line.size() ) p = 0;
			}
		}
		AllPass( echo, rate, 5.1f );
		AllPass( echo, rate, 1.7f );
		for( int k = 0; k < 4; ++k ){
			const size_t late = (size_t)( rate * tapMs[ side ][ k ] / 1000.0f );
			for( size_t i = late; i < n; ++i ) echo[ i ] += src[ i - late ] * tapGain[ k ];
		}
		for( size_t i = 0; i < n; ++i ) out[ i * 2 + side ] = echo[ i ];
	}
	const size_t fade = rate * 3 / 10;
	double energyIn = 0.0, energyOut = 0.0;
	for( float v : in ) energyIn += (double) v * v;
	for( size_t i = 0; i < n; ++i ){
		const float tail = n - i < fade ? (float)( n - i ) / fade : 1.0f;
		for( int side = 0; side < 2; ++side ){
			float& v = out[ i * 2 + side ];
			v *= tail;
			energyOut += 0.5 * v * v;
		}
	}
	if( energyOut <= 0.0 ) return;
	const float scale = (float) sqrt( energyIn / energyOut ) * strength;
	for( float& v : out ){
		v *= scale;
		const float high = (float) fabs( v ) - 0.8f;		// a soft ceiling at 1
		if( high > 0.0f ) v = ( v < 0.0f ? -1.0f : 1.0f ) * ( 0.8f + 0.2f * (float) tanh( high / 0.2f ) );
	}
}

enum {
	ROOM_VOICES = 4,							// echoes of one sound at the same time (steps follow each other quickly)
	ROOM_CACHE_BYTES = 24 * 1024 * 1024,		// the echoes kept; the longest unused go first
};
struct RoomSound { IDirectSoundBuffer* voice[ ROOM_VOICES ]; DWORD started[ ROOM_VOICES ]; size_t bytes; DWORD used; };
static std::map<std::string, RoomSound> RoomCache;		// "file name" -> its echo
static size_t RoomBytes = 0;
static IDirectSoundBuffer* RoomLine = nullptr;			// the echo of the line being spoken

static bool RoomHere()		// under a roof: not in the town (or a level built like it), not in the menus
{
	return HorrorRoomWet > 0 && gbRunGame && DirectSoundPtr && Dungeon != DUN_0_TOWN && Dungeon->graphType != DT_0_TOWN;
}

static void RoomStop()
{
	for( auto& it : RoomCache ) for( IDirectSoundBuffer* voice : it.second.voice ) if( voice ) voice->Stop();
	RoomLine = nullptr;
}

static void RoomRelease( RoomSound& room )
{
	for( IDirectSoundBuffer*& voice : room.voice ){
		if( !voice ) continue;
		if( voice == RoomLine ) RoomLine = nullptr;
		voice->Stop();
		voice->Release();
		voice = nullptr;
	}
}

static void RoomFree()
{
	for( auto& it : RoomCache ) RoomRelease( it.second );
	RoomCache.clear();
	RoomBytes = 0;
}

static bool RoomBusy( const RoomSound& room )
{
	for( IDirectSoundBuffer* voice : room.voice ){
		DWORD status = 0;
		if( voice && voice->GetStatus( &status ) == DS_OK && ( status & DSBSTATUS_PLAYING ) ) return true;
	}
	return false;
}

static RoomSound* RoomFind( const char* name )
{
	auto found = RoomCache.find( name );
	if( found == RoomCache.end() ) return nullptr;
	found->second.used = GetTickCount();
	return &found->second;
}

// works out the echo of a sound; one that fails is remembered as silent, so it is tried once
static RoomSound* RoomMake( const char* name, const std::vector<float>& mono, int rate )
{
	const int step = rate >= 32000 ? 4 : rate >= 16000 ? 2 : 1;		// an echo is dull anyway: half the memory or less
	std::vector<float> reduced( mono.size() / step );
	for( size_t i = 0; i < reduced.size(); ++i ){
		float v = 0.0f;
		for( int k = 0; k < step; ++k ) v += mono[ i * step + k ];
		reduced[ i ] = v / step;
	}
	std::vector<float> echo;
	if( !reduced.empty() ) RoomEcho( reduced, rate / step, HorrorRoomWet / 100.0f, echo );
	const size_t bytes = echo.size() * 2;
	while( RoomBytes + bytes > ROOM_CACHE_BYTES ){
		auto oldest = RoomCache.end();
		for( auto it = RoomCache.begin(); it != RoomCache.end(); ++it ){
			if( !it->second.bytes || RoomBusy( it->second ) ) continue;
			if( oldest == RoomCache.end() || (int)( it->second.used - oldest->second.used ) < 0 ) oldest = it;
		}
		if( oldest == RoomCache.end() ) break;
		RoomBytes -= oldest->second.bytes;
		RoomRelease( oldest->second );
		RoomCache.erase( oldest );
	}
	RoomSound& room = RoomCache[ name ];
	room.voice[ 0 ] = echo.empty() ? nullptr : StereoBuffer( echo, rate / step );
	room.bytes = room.voice[ 0 ] ? bytes : 0;
	room.used = GetTickCount();
	RoomBytes += room.bytes;
	return &room;
}

// plays the echo on a free voice (else on the one that started first)
static IDirectSoundBuffer* RoomStart( RoomSound& room, int volume, int pan )
{
	if( !room.voice[ 0 ] ) return nullptr;
	const DWORD now = GetTickCount();
	const int voices = DuplicateSounds ? ROOM_VOICES : 1;
	int pick = -1;
	for( int i = 0; i < voices && pick < 0; ++i ){
		if( !room.voice[ i ] && DirectSoundPtr->DuplicateSoundBuffer( room.voice[ 0 ], &room.voice[ i ] ) != DS_OK ){
			room.voice[ i ] = nullptr;
			break;
		}
		DWORD status = 0;
		if( room.voice[ i ]->GetStatus( &status ) == DS_OK && !( status & DSBSTATUS_PLAYING ) ) pick = i;
	}
	if( pick < 0 ){
		pick = 0;
		for( int i = 1; i < voices; ++i ) if( room.voice[ i ] && now - room.started[ i ] > now - room.started[ pick ] ) pick = i;
	}
	IDirectSoundBuffer* voice = room.voice[ pick ];
	if( voice == RoomLine ) RoomLine = nullptr;
	voice->Stop();
	voice->SetCurrentPosition( 0 );
	voice->SetVolume( volume );
	voice->SetPan( pan );
	const HRESULT result = voice->Play( 0, 0, 0 );
	if( result == DSERR_BUFFERLOST ){ RoomFree(); return nullptr; }		// the device lost them: made again next time
	if( result != DS_OK ) return nullptr;
	room.started[ pick ] = now;
	return voice;
}

// a hero's own voice: the lines and cries of the playable characters
static bool HeroVoice( const Sound& sound )
{
	static const char* const folders[] = { "sfx\\warrior\\", "sfx\\rogue\\", "sfx\\sorceror\\", "sfx\\monk\\", "sfx\\monkold\\", "sfx\\player\\" };
	for( const char* folder : folders ) if( !_strnicmp( sound.name, folder, strlen( folder ) ) ) return true;
	return false;
}

static int VoiceVolume( int volume )
{
	return max( (int) DSBVOLUME_MIN, volume + PercentToVolume( HorrorVoiceVolume ) );
}

int HorrorVoiceLoudness( int volume ){ return VoiceVolume( volume ); } // for the voice packs

// how loud a sound that has its echo is played itself
static int RoomDry( int volume )
{
	return max( (int) DSBVOLUME_MIN, volume + PercentToVolume( HorrorRoomDry ) );
}

int HorrorRoomPlay( Sound& sound, int volume, int pan )
{
	if( HeroVoice( sound ) ) return VoiceVolume( volume );
	if( !RoomHere() || volume <= VOL_MIN || is( sound.id, S_75_I_TITLEMOV, S_76_I_TITLSLCT, S_77_BLANK ) ) return volume;	// not the menu's clicks
	RoomSound* room = RoomFind( sound.name );
	if( !room ){
		std::vector<float> mono;
		if( !ReadSound( sound, 8000000, mono ) ) return volume;
		room = RoomMake( sound.name, mono, sound.WAVEFORMAT.nSamplesPerSec );
	}
	return RoomStart( *room, volume, pan / 2 ) ? RoomDry( volume ) : volume;		// an echo comes from all around
}

void HorrorRoomSpeechStop()
{
	if( RoomLine ) RoomLine->Stop();
	RoomLine = nullptr;
}

// a spoken line is streamed from its file, which is read once more here for the echo
int HorrorRoomSpeech( Sound& sound, int volume, int pan )
{
	HorrorRoomSpeechStop();
	if( HeroVoice( sound ) ) return VoiceVolume( volume );
	if( !RoomHere() || volume <= VOL_MIN ) return volume;
	RoomSound* room = RoomFind( sound.name );
	if( !room ){
		HANDLE file = nullptr;
		if( !File_Open( sound.name, &file, FIVE_TRY ) ) return volume;
		const DWORD size = File_GetSize( file, nullptr );
		std::vector<uchar> data;
		if( size >= 44 && size <= 8000000 ){
			data.resize( size );
			if( !File_Read( file, &data[ 0 ], size ) ) data.clear();
		}
		File_Close( file );
		std::vector<float> mono;
		int rate = 0;
		if( data.empty() || !ReadWav( &data[ 0 ], data.size(), mono, rate ) ) return volume;
		room = RoomMake( sound.name, mono, rate );
	}
	RoomLine = RoomStart( *room, volume, pan / 2 );
	return RoomLine ? RoomDry( volume ) : volume;
}

// ---------------------------------------------------------------- creatures heard from afar
enum { LURK_NEAR = 9, LURK_BANDS = 3 };
struct LurkSound { IDirectSoundBuffer* buffer; };
static std::map<std::string, LurkSound> LurkCache;		// "file name|band" -> the sound with its reverb

void HorrorSoundStop()
{
	for( auto& it : LurkCache ) if( it.second.buffer ) it.second.buffer->Stop();
	RoomStop();
}

static void LurkFree()
{
	for( auto& it : LurkCache ){
		if( it.second.buffer ){ it.second.buffer->Stop(); it.second.buffer->Release(); }
	}
	LurkCache.clear();
}

void HorrorSoundFree()		// before the sound device goes
{
	HorrorAmbientStop();
	LurkFree();
	RoomFree();
}

// A large stone hall, heard from far off. The direct sound is muffled and mostly lost; what reaches the ear is the echo, made from
// the sound after it has been smeared (so that nothing starts sharply), by two sets of delay lines of different lengths for left
// and right. 'out' is stereo, left and right in turn.
static void Hall( const std::vector<float>& in, int rate, int band, float amount, std::vector<float>& out )
{
	static const float seconds[ LURK_BANDS ] = { 2.8f, 3.6f, 4.6f };		// until the echo has died away (-60 dB)
	static const float wet    [ LURK_BANDS ] = { 0.90f, 1.05f, 1.20f };
	static const float dry    [ LURK_BANDS ] = { 0.28f, 0.13f, 0.04f };
	static const float cut    [ LURK_BANDS ] = { 2200.f, 1400.f, 900.f };	// above this (Hz) it gets duller
	static const float combMs [ 2 ][ 6 ] = { { 43.7f, 53.1f, 61.3f, 70.9f, 79.3f, 88.7f }, { 47.9f, 57.1f, 65.9f, 74.3f, 83.9f, 93.1f } };
	static const float smearMs[ 3 ] = { 23.3f, 14.9f, 9.1f };
	static const float passMs [ 2 ] = { 5.9f, 2.3f };

	const size_t n = in.size() + (size_t)( rate * seconds[ band ] );
	// the distance: two low passes in a row
	std::vector<float> src( n, 0.0f );
	const float a = (float) exp( -6.2831853 * cut[ band ] / rate );
	float low1 = 0.0f, low2 = 0.0f;
	for( size_t i = 0; i < n; ++i ){
		low1 = ( i < in.size() ? in[ i ] : 0.0f ) * ( 1.0f - a ) + low1 * a;
		low2 = low1 * ( 1.0f - a ) + low2 * a;
		src[ i ] = low2;
	}
	std::vector<float> smeared( src );
	for( float ms : smearMs ) AllPass( smeared, rate, ms );

	const float much = min( amount, 1.0f );
	const float direct = 1.0f - ( 1.0f - dry[ band ] ) * much;
	out.assign( n * 2, 0.0f );
	for( int side = 0; side < 2; ++side ){
		std::vector<float> echo( n, 0.0f );
		for( int c = 0; c < 6; ++c ){
			std::vector<float> line( (size_t)( rate * combMs[ side ][ c ] / 1000.0f ) + 1, 0.0f );
			const float feedback = (float) pow( 10.0, -3.0 * ( combMs[ side ][ c ] / 1000.0 ) / seconds[ band ] );
			float damped = 0.0f;
			for( size_t i = 0, p = 0; i < n; ++i ){
				const float y = line[ p ];
				damped = y * 0.62f + damped * 0.38f;
				line[ p ] = smeared[ i ] + damped * feedback;
				echo[ i ] += y * ( 1.0f / 6.0f );
				if( ++p == line.size() ) p = 0;
			}
		}
		for( float ms : passMs ) AllPass( echo, rate, ms );
		for( size_t i = 0; i < n; ++i ) out[ i * 2 + side ] = src[ i ] * direct + echo[ i ] * wet[ band ] * amount;
	}
	float peakIn = 0.0f, peakOut = 0.0f;
	for( size_t i = 0; i < in.size(); ++i ) peakIn = max( peakIn, (float) fabs( in[ i ] ) );
	const size_t fade = rate / 2;
	for( size_t i = 0; i < n; ++i ){
		const float tail = n - i < fade ? (float)( n - i ) / fade : 1.0f;
		for( int side = 0; side < 2; ++side ){
			out[ i * 2 + side ] *= tail;
			peakOut = max( peakOut, (float) fabs( out[ i * 2 + side ] ) );
		}
	}
	if( peakOut > 0.0f ){		// as loud at its peak as the sound itself; how far it is, is the volume's business
		const float scale = min( 4.0f, peakIn / peakOut );
		for( auto& v : out ) v *= scale;
	}
}

// the sound of 'band' for this loaded sound, made on first use
static IDirectSoundBuffer* LurkBuffer( Sound& sound, int band )
{
	char key[ 80 ];
	sprintf( key, "%s|%i", sound.name, band );
	auto found = LurkCache.find( key );
	if( found != LurkCache.end() ) return found->second.buffer;
	if( LurkCache.size() >= 40 ) LurkFree();
	LurkCache[ key ].buffer = nullptr;		// whatever happens, one try

	std::vector<float> in, out;
	if( !ReadSound( sound, 4000000, in ) ) return nullptr;
	const int rate = sound.WAVEFORMAT.nSamplesPerSec;
	Hall( in, rate, band, HorrorLurkReverb / 100.0f, out );
	IDirectSoundBuffer* buffer = StereoBuffer( out, rate );
	LurkCache[ key ].buffer = buffer;
	return buffer;
}

static void HorrorLurkTick()
{
	static int wait = 200;
	static int level = -1;
	if( level != (int)(DUNGEON) Dungeon ){		// a new level: the old creatures' sounds go, a moment of quiet first
		level = (int)(DUNGEON) Dungeon;
		LurkFree();
		wait = 20 * 6;
		return;
	}
	if( HorrorLurkSounds <= 0 || Dungeon == DUN_0_TOWN || !IsDirectSoundAllocated || !IsSoundEnable || gbBufferMsgs != BUFFER_OFF ) return;
	if( --wait > 0 ) return;
	const int average = HorrorLurkSounds * 20;		// game ticks
	wait = average / 2 + rand() % ( average + 1 );

	const Player& me = Players[ CurrentPlayerIndex ];
	int found[ 256 ], count = 0;
	for( int i = 0; i < MonstersCount && count < 256; ++i ){
		const int mi = MonsterIndexes[ i ];
		if( mi < SummonMonsters_Count ) continue;
		const Monster& m = Monsters[ mi ];
		if( ( m.CurrentLife >> 6 ) <= 0 || m.CurAction == A_6_DEATH || ( m.flag & MF_6_FRIENDLY ) || m.newBossId || !m.SpritePtr ) continue;
		if( max( abs( m.Row - me.Row ), abs( m.Col - me.Col ) ) < LURK_NEAR ) continue;
		found[ count++ ] = mi;
	}
	if( !count ) return;
	// of two picked at random the nearer one: what is closer is heard a bit more often
	int pick = found[ rand() % count ];
	const int other = found[ rand() % count ];
	auto distance = [&]( int mi ){ return max( abs( Monsters[ mi ].Row - me.Row ), abs( Monsters[ mi ].Col - me.Col ) ); };
	if( distance( other ) < distance( pick ) ) pick = other;
	const Monster& monster = Monsters[ pick ];

	int type = rand() % 2 ? MST_3_SATTACK : MST_0_ATTACK;		// its calls only: no sounds of being hit or of dying
	const int first = S_COUNT + monster.SpriteIndex * Monster_Sound_Max_8;
	const int take = rand() % 2;
	if( !Sounds[ first + type * 2 + take ].buffer ) type = MST_0_ATTACK;	// not every creature has a special sound
	Sound& sound = Sounds[ first + type * 2 + take ];
	if( !sound.buffer ) return;

	const int d = distance( pick );
	const int band = d < 20 ? 0 : d < 40 ? 1 : 2;
	IDirectSoundBuffer* buffer = LurkBuffer( sound, band );
	if( !buffer ) return;
	const int volume = SoundVolume - ( 1100 + ( d - LURK_NEAR ) * 35 ) + PercentToVolume( HorrorLurkVolume );
	if( volume <= VOL_MIN ) return;
	int pan = ( ( monster.Row - me.Row ) - ( monster.Col - me.Col ) ) * 96;
	pan = max( -2500, min( 2500, pan ) );
	buffer->Stop();
	buffer->SetCurrentPosition( 0 );
	buffer->SetVolume( min( 0, volume ) );
	buffer->SetPan( pan );
	if( buffer->Play( 0, 0, 0 ) == DSERR_BUFFERLOST ) LurkFree();	// the device lost it: made again next time
}

// once per game tick (ProcessPlayers)
void HorrorSoundTick()
{
	HorrorAmbientTick();
	HorrorLurkTick();
}
