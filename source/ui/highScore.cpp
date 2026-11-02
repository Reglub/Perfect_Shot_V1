#include "highscore.h"

#include <fstream>

// Decides what "better" means.
// Higher is better right now. For golf-style scoring (fewest strokes wins),
// change '>' to '<'.
static bool IsBetter(int newScore, int oldScore)
{
    return newScore > oldScore;
}

HighScores::HighScores(const std::string& filePath)
    : m_filePath(filePath)
{
    Load();
}

bool HighScores::Submit(int level, int score)
{
    auto it = m_bestScores.find(level);

    if (it != m_bestScores.end() && !IsBetter(score, it->second))
        return false;   // Didn't beat the existing best

    m_bestScores[level] = score;
    Save();
    return true;
}

bool HighScores::HasScore(int level) const
{
    return m_bestScores.count(level) > 0;
}

int HighScores::GetBest(int level) const
{
    auto it = m_bestScores.find(level);
    return (it != m_bestScores.end()) ? it->second : 0;
}

void HighScores::Clear()
{
    m_bestScores.clear();
    Save();
}

// Keeps each level's entry, so HasScore() stays true and the level stays unlocked.
// Works because higher is better: any real score beats 0.
// If you switch IsBetter to '<', reset to -1 instead and let Submit replace it.
void HighScores::ResetBestScores()
{
    for (auto& entry : m_bestScores)
        entry.second = 0;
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