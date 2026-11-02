#pragma once

// forward declaration of the HighScores class
class HighScores;

// What the player clicked
enum class MenuAction
{
    None,
	PlayLevel,
	Endless,
	Quit,
	ResetProgress,   // Debug: lock every level except the first
	ResetScores      // Debug: clear best scores but keep levels unlocked
};

// Creates the main menu
class MainMenu
{
public:
	// Construct with a reference to the high scores to show the best score per level
    explicit MainMenu(const HighScores& scores);

	// Update the menu and return what the player clicked
    MenuAction Update();
	// Draw the menu
    void Draw() const;

	// Get the level the player chose to play
	int GetChosenLevel() const { return m_chosenLevel; }

private:
	const HighScores& m_scores;
	
	// What the player clicked (if anything) since the last update
	mutable MenuAction m_pending = MenuAction::None;
	// Default difficulty and dark mode settings
	mutable int m_levelPage = 0;
	mutable int m_chosenLevel = 0;
	mutable int m_difficulty = 0;
	mutable bool m_darkMode = true;
	// Shows the debug reset buttons
	mutable bool m_showProgress = false;

	// Which theme is loaded
	int m_appliedDifficulty = -1;
	bool m_appliedDarkMode = true;
};