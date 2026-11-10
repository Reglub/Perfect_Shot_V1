#pragma once

#include <map>
#include <string>

// Stores the best score for each level and saves them to a local text file.
// The file is loaded automatically on creation and saved after every new best.
class HighScores
{
public:
    explicit HighScores(const std::string& filePath = "highscores.txt");

    // Records a score for a level. Returns true (and saves) if it beats the old best.
    bool Submit(int level, int score);

    bool HasScore(int level) const;   // Has this level ever been completed?
    int  GetBest(int level) const;    // Best score for the level, or 0 if none yet

    void Clear();   // Wipes all scores (and the save file)
    void ResetBestScores();   // Sets every best to -1 but keeps the levels unlocked

private:
    void Load();
    void Save() const;

    std::string        m_filePath;
    std::map<int, int> m_bestScores;   // level -> best score
};