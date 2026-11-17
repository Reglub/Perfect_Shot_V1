#include "audio.h"


Audio::Audio()
{
	InitAudioDevice(); // turn the sound system on


	m_menuMusic = LoadMusicStream("assets/music/MainMenu.wav"); // load the music into the game
	m_menuMusic.looping = true; // sets the bool of music playing to true
	SetMusicVolume(m_menuMusic, 0.3f); // set volume of music volume

	PlayMusicStream(m_menuMusic); // plays music on startup

	// saves sfx audio
	m_hitSound = LoadSound("assets/sfx/Hit.wav");
	m_winSound = LoadSound("assets/sfx/Win.wav");

}

Audio::~Audio()
{
	UnloadMusicStream(m_menuMusic); // clear the music from memory
	UnloadSound(m_hitSound);
	UnloadSound(m_winSound);
	CloseAudioDevice(); // stop music
}

void Audio::Update()
{
	UpdateMusicStream(m_menuMusic); // keep sending to music to speakers
}

// Decides which sound each event makes
void Audio::OnEvent(const Event& event)
{
	switch (event.type)
	{
	case EventType::ShotFired:   PlayHit(0.3f + 0.7f * event.strength); break;
	case EventType::BallHitWall: PlayHit(0.5f); break;
	case EventType::BallInHole:  PlayWin(); break;
	default: break;
	}
}

void Audio::PlayHit(float volume)
{
	SetSoundVolume(m_hitSound, volume);
	PlaySound(m_hitSound);

}

void Audio::PlayWin(float volume)
{

	SetSoundVolume(m_winSound, volume);
	PlaySound(m_winSound);

}