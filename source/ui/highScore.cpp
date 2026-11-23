#include "highScore.h"

#include <fstream>

// Decides what "better" means.
// The score is the number of attempts, so fewer is better (golf-style).
static bool IsBetter(int newScore, int oldScore)
{
    return newScore < oldScore;
}

// Loads the scores from a file, or starts empty if the file doesn't exist yet.
HighScores::HighScores(const std::string& filePath)
    : m_filePath(filePath)
{
    Load();
}

// records new score if it's better than the existing one
bool HighScores::Submit(int level, int score)
{
    auto it = m_bestScores.find(level);

    if (it != m_bestScores.end() && it->second > 0 && !IsBetter(score, it->second))
        return false;   // Didn't beat the existing best

    m_bestScores[level] = score;
    Save();
    return true;
}

// Returns true if a score exists for the level (even if it's -1, which means "no score yet")
bool HighScores::HasScore(int level) const
{
    return m_bestScores.count(level) > 0;
}

// Returns the best score for a level, or 0 if no score yet
int HighScores::GetBest(int level) const
{
    auto it = m_bestScores.find(level);
    return (it != m_bestScores.end()) ? it->second : 0;
}

// Clears all scores and saves the empty state to the file
void HighScores::Clear()
{
    m_bestScores.clear();
    Save();
}

// resets all best scores to -1, which means "no score yet"
void HighScores::ResetBestScores()
{
    for (auto& entry : m_bestScores)
        entry.second = -1;
    Save();
}

// File format: plain text, one "level score" pair per line, e.g.
//   1 350
//   2 120
void HighScores::Load()
{
    m_bestScores.clear();

    std::ifstream file(m_filePath);
    if (!file) return;   // No save file yet, that's fine

    int level, score;
    while (file >> level >> score) m_bestScores[level] = score;
}

void HighScores::Save() const
{
    std::ofstream file(m_filePath);
    for (const auto& entry : m_bestScores)
        file << entry.first << ' ' << entry.second << '\n';   // level, score
}