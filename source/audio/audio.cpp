#include "audio.h"


Audio::Audio()
{
	InitAudioDevice(); // turn the sound system on


	m_menuMusic = LoadMusicStream("assets/music/MenuMusic.wav"); // load the music into the game
	m_menuMusic.looping = true; // sets the bool of music playing to true
	SetMusicVolume(m_menuMusic, 0.5f); // set volume of music volume

	PlayMusicStream(m_menuMusic); // plays music on startup

}

Audio::~Audio()
{
	UnloadMusicStream(m_menuMusic); // clear the music from memory
	CloseAudioDevice(); // stop music
}

void Audio::Update()
{
	UpdateMusicStream(m_menuMusic); // keep sending to music to speakers
}