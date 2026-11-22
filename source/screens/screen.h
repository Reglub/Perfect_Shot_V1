#pragma once

#include <memory>

// forward declarations
class HighScores;
class EventListener;

// one sentence: base class for screens

// services include things that can outlive a screen
struct Services
{
    HighScores& scores;
    EventListener& sound;
};

struct ScreenRequest;

// One thing the player can be doing: the menu, a match, the exit prompt...
class Screen
{
public:
    virtual ~Screen() = default;

    virtual ScreenRequest Tick() = 0;                  // update, then say what should happen next
    virtual void Draw() const {}                       // draw only: change nothing
    virtual ScreenRequest Gui();                       // raygui widgets, which draw AND report clicks
    virtual bool IsOverlay() const { return false; }   // true: the screen underneath stays visible
	virtual bool ShowCursor() const { return true; }   // show/hide the mouse cursor
};

// What a screen asks the stack to do after its Tick or Gui
struct ScreenRequest
{
    enum class Action { Stay, Push, Pop, Replace, Quit };

    Action action = Action::Stay;
    std::unique_ptr<Screen> next;   // the new screen, for Push and Replace

    static ScreenRequest Stay() { return {}; }
    static ScreenRequest Pop() { return { Action::Pop, nullptr }; }
    static ScreenRequest Quit() { return { Action::Quit, nullptr }; }
    static ScreenRequest Push(std::unique_ptr<Screen> screen) { return { Action::Push, std::move(screen) }; }
    static ScreenRequest Replace(std::unique_ptr<Screen> screen) { return { Action::Replace, std::move(screen) }; }
};

inline ScreenRequest Screen::Gui() { return ScreenRequest::Stay(); }