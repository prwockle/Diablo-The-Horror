Ambient tracks: they play wherever there is no music (every floor but the last two of each area, side areas,
and town once the theme is over; see HorrorMusicFloors and HorrorTownThemeOnce in config.ini).

Put Ogg Vorbis files here (.ogg, mono or stereo):

  town.ogg  cathedral.ogg  catacombs.ogg  caves.ogg  hell.ogg  nest.ogg  crypt.ogg

For one floor only (it wins over the area file): level01.ogg ... level30.ogg, by the floor number the game shows
  01-06 Cathedral, 07-13 Catacombs, 14-18 Caves, 19-22 Hell, 23-26 Nest, 27-30 Crypt

A track loops for as long as you stay, and fades out when music begins or you walk into a place with another
track. Loudness follows the music volume (HorrorAmbientVolume sets it as a percentage), so switching the music
off silences these too. Remove or rename a file to leave the place with the game's own ambient sounds.
