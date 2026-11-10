#pragma once

#include "raylib.h"

// Owns the sound system, the sound effects and the menu music.

class Audio
{
public:
	Audio();  // runs on game startup
	~Audio(); // closes on game closing

	//one sound system
	Audio(const Audio&) = delete;
	Audio& operator=(const Audio&) = delete;

	// call every frame while music is fed through the speakers
	void Update();
	void PlayHit(float volume = 1.0f);
	void PlayWin(float volume = 1.0f);


private:

	Music m_menuMusic{};  // saves the actual menu song
	Sound m_hitSound{};
	Sound m_winSound{};
};