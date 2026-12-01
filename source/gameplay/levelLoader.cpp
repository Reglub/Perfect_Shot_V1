#include "gameplay/levelLoader.h"
#include "gameplay/surface.h"
#include "actors/hole.h"
#include "actors/obstacle.h"
#include "actors/turret.h"
#include "actors/blackHole.h"
#include "actors/key.h"
#include "actors/door.h"

#include "raymath.h"

#include <fstream>
#include <sstream>
#include <string>
#include <vector>

namespace
{
    std::string PathFor(int number)
    {
        return TextFormat("assets/levels/level%d.txt", number);
    }

    // One line of the file, with its line number for warnings
    struct Line
    {
        int number;
        std::string text;
    };

    // Every line that isn't blank or only a note. Notes (# to the end of the line) are cut off.
    std::vector<Line> ReadLines(const std::string& path)
    {
        std::vector<Line> lines;
        std::ifstream file(path);
        std::string text;
        for (int number = 1; std::getline(file, text); ++number)
        {
            text = text.substr(0, text.find('#'));   // find gives npos (= "to the end") if there's no #
            std::istringstream words(text);
            std::string first;
            if (words >> first) lines.push_back(Line{ number, text });
        }
        return lines;
    }

    void Warn(const std::string& path, const Line& line, const char* problem)
    {
        TraceLog(LOG_WARNING, "LEVEL: %s line %d: %s  (\"%s\")", path.c_str(), line.number, problem, line.text.c_str());
    }

    // "rect x y w h" or "circle x y r", then any "move dx dy seconds" / "spin degrees"
    bool ReadObstacle(std::istringstream& in, Level& level)
    {
        std::string shape;
        in >> shape;

        Obstacle obstacle = Obstacle::MakeCircle(0, 0, 0);   // replaced just below
        if (shape == "rect")
        {
            float x, y, w, h;
            if (!(in >> x >> y >> w >> h)) return false;
            obstacle = Obstacle::MakeRect(x, y, w, h);
        }
        else if (shape == "circle")
        {
            float x, y, r;
            if (!(in >> x >> y >> r)) return false;
            obstacle = Obstacle::MakeCircle(x, y, r);
        }
        else return false;

        std::string option;
        while (in >> option)
        {
            if (option == "move")
            {
                float dx, dy, seconds;
                if (!(in >> dx >> dy >> seconds)) return false;
                obstacle.Moving(Vector2{ dx, dy }, seconds);
            }
            else if (option == "spin")
            {
                float degreesPerSecond;
                if (!(in >> degreesPerSecond)) return false;
                obstacle.Rotating(degreesPerSecond);
            }
            else return false;
        }

        level.Spawn<Obstacle>(obstacle);
        return true;
    }

    // "zone <surface> rect x y w h" or "zone <surface> circle x y r"
    bool ReadZone(std::istringstream& in, Level& level)
    {
        std::string name, shape;
        Surface surface;
        if (!(in >> name >> shape) || !FindSurface(name, surface)) return false;

        if (shape == "rect")
        {
            float x, y, w, h;
            if (!(in >> x >> y >> w >> h)) return false;
            level.AddSurfaceRect(Rectangle{ x, y, w, h }, surface);
            return true;
        }
        if (shape == "circle")
        {
            float x, y, r;
            if (!(in >> x >> y >> r)) return false;
            level.AddSurfaceCircle(Vector2{ x, y }, r, surface);
            return true;
        }
        return false;
    }

    // "blackhole x y radius pull p strength s": the ball is swallowed inside radius,
    // and pulled from as far as p, with strength s at the centre
    bool ReadBlackHole(std::istringstream& in, Level& level)
    {
        Vector2 center;
        float radius;
        if (!(in >> center.x >> center.y >> radius)) return false;

        float pullRadius = 0.0f;
        float strength = 0.0f;
        std::string option;
        while (in >> option)
        {
            float value;
            if (!(in >> value)) return false;

            if (option == "pull")          pullRadius = value;
            else if (option == "strength") strength = value;
            else return false;
        }
        if (pullRadius <= radius || strength <= 0.0f) return false;   // both are needed

        level.Spawn<BlackHole>(center, radius, pullRadius, strength);
        return true;
    }

    // "hill x y width length height h falloff f", optionally "round r"
    bool ReadHill(std::istringstream& in, Level& level)
    {
        Rectangle area;
        if (!(in >> area.x >> area.y >> area.width >> area.height)) return false;

        float height = 0.0f;
        float falloff = 0.0f;
        float roundness = 1.0f;   // fully round unless the line says otherwise
        std::string option;
        while (in >> option)
        {
            float value;
            if (!(in >> value)) return false;

            if (option == "height" || option == "h")            height = value;
            else if (option == "falloff" || option == "f")      falloff = value;
            else if (option == "roundness" || option == "r")    roundness = Clamp(value, 0.0f, 1.0f);
            else return false;
        }
        if (height == 0.0f || falloff <= 0.0f) return false;   // both are needed

        level.GetHills().Add(area, roundness, height, falloff);
        return true;
    }
}

namespace LevelLoader
{
    bool Exists(int number)
    {
        return FileExists(PathFor(number).c_str());
    }

    Level Load(int number)
    {
        const std::string path = PathFor(number);
        const std::vector<Line> lines = ReadLines(path);
        if (lines.empty()) TraceLog(LOG_WARNING, "LEVEL: %s is missing or empty", path.c_str());

        // Pass 1: the level's size and tee are needed before anything can be placed,
        // so they're found first, wherever they are in the file
        Vector2 size = { 1600, 800 };
        Surface ground = Surface::Felt;
        Vector2 tee = { 800, 400 };
        for (const Line& line : lines)
        {
            std::istringstream in(line.text);
            std::string word, surfaceName;
            in >> word;

            if (word == "size")
            {
                if (!(in >> size.x >> size.y)) Warn(path, line, "expected: size width height [surface]");
                if (in >> surfaceName && !FindSurface(surfaceName, ground)) Warn(path, line, "unknown surface");
            }
            else if (word == "tee")
            {
                if (!(in >> tee.x >> tee.y)) Warn(path, line, "expected: tee x y");
            }
        }

        Level level(tee, size, ground);

        // Pass 2: everything else, in file order (later zones win, later actors are drawn on top)
        for (const Line& line : lines)
        {
            std::istringstream in(line.text);
            std::string word;
            in >> word;

            if (word == "size" || word == "tee") continue;   // done in pass 1

            bool ok = false;
            if (word == "zone")          ok = ReadZone(in, level);
            else if (word == "hill")     ok = ReadHill(in, level);
            else if (word == "obstacle") ok = ReadObstacle(in, level);
            else if (word == "blackhole") ok = ReadBlackHole(in, level);
            else if (word == "hole")
            {
                float x, y, r;
                ok = static_cast<bool>(in >> x >> y >> r);
                if (ok) level.Spawn<Hole>(Vector2{ x, y }, r);
            }
            else if (word == "turret")
            {
                float x, y;
                ok = static_cast<bool>(in >> x >> y);
                if (ok) level.Spawn<Turret>(Vector2{ x, y });
            }
            else if (word == "key")
            {
                float x, y, radius; std::string channelWord; int channel;
                ok = static_cast<bool>(in >> x >> y >> radius >> channelWord >> channel) && channelWord == "channel";
                if (ok) level.Spawn<Key>(Vector2{ x, y }, radius, channel);
            }
            else if (word == "door")
            {
                Rectangle r; std::string channelWord, openWord; int channel; Vector2 offset; float seconds;
                ok = static_cast<bool>(in >> r.x >> r.y >> r.width >> r.height >> channelWord >> channel
                    >> openWord >> offset.x >> offset.y >> seconds)
                    && channelWord == "channel" && openWord == "open" && seconds > 0.0f;
                if (ok) level.Spawn<Door>(r, channel, offset, seconds);
            }
            else
            {
                Warn(path, line, "unknown word at the start");
                continue;
            }

            if (!ok) Warn(path, line, "couldn't read this line, skipped");
        }

        return level;
    }
}