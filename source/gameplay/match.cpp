#include "gameplay/match.h"
#include "gameplay/levelLoader.h"
#include "gameplay/surface.h"
#include "actors/ball.h"
#include "actors/bullet.h"
#include "ui/highScore.h"
#include "physics/spinPhysics.h"
#include "core/config.h"

#include "raymath.h"

#include <algorithm>

// helpers
namespace
{
    // In chaos everyone shoots at once, so the balls start a little apart. Neighbours still overlap
    // slightly (a ball is 40 across), and the ghost rule handles that. A short row for 2 or 3 players,
    // a square for 4. The numbers are in steps of ChaosSpacing; row = how many players.
    // In classic everyone starts exactly on the tee, which is fairest when taking turns.
    constexpr float ChaosSpacing = 30.0f;   // pixels between neighbouring starts
    const Vector2 ChaosStarts[4][4] =
    {
        { {  0.0f,  0.0f } },                                                             // 1 player
        { { -0.5f,  0.0f }, { 0.5f,  0.0f } },                                            // 2 players
        { { -1.0f,  0.0f }, { 0.0f,  0.0f }, { 1.0f, 0.0f } },                            // 3 players
        { { -0.5f, -0.5f }, { 0.5f, -0.5f }, { -0.5f, 0.5f }, { 0.5f, 0.5f } },           // 4 players
    };

    Vector2 StartOffset(Match::Mode mode, int player, int playerCount)
    {
        if (mode != Match::Mode::Chaos) return Vector2{ 0, 0 };
        return Vector2Scale(ChaosStarts[playerCount - 1][player], ChaosSpacing);
    }
}

Match::Match(int levelNumber, int playerCount, Mode mode, HighScores& scores)
    : m_scores(scores)
    , m_levelNumber(levelNumber)
    , m_mode(mode)
    , m_level(LevelLoader::Load(levelNumber))
{
    playerCount = std::clamp(playerCount, 1, MaxPlayers);

    // The balls go in last, so they're on top of everything in the level
    const Vector2 tee = m_level.GetTeePosition();
    for (int i = 0; i < playerCount; ++i)
    {
        PlayerState player;
        player.start = Vector2Add(tee, StartOffset(mode, i, playerCount));
        player.shotStart = player.start;   // before the first shot, "back to the shot" means the start
        player.ball = &m_level.Spawn<Ball>(player.start, i);
        m_players.push_back(player);
    }

    AddEdgeWalls();
    AddBodies();

    // Every ball goes on the ball layer. Balls that start on top of each other start as ghosts.
    for (PlayerState& player : m_players) SetGhost(player, OverlapsAnotherBall(player));

    // Tell the level which actors are balls (the hole, black holes, keys and turrets need to know)
    for (const PlayerState& player : m_players)
        Publish(Event{ EventType::PawnSpawned, player.start, 0.0f, 0.0f, player.ball });
    Deliver();
}

Match::PlayerState* Match::FindPlayer(const Actor* actor)
{
    for (PlayerState& player : m_players)
        if (player.ball == actor) return &player;
    return nullptr;
}

// Classic: only the current player, and only between shots. Chaos: anyone whose ball is still.
// Nobody once the match is won, or once their ball is in the hole.
bool Match::CanShoot(int player) const
{
    const PlayerState& p = m_players[player];
    if (m_state == State::Won || p.finished) return false;
    if (m_mode == Mode::Chaos) return p.ball->IsStill();
    return m_state == State::Aiming && player == m_current;
}

//------------------------------------------------------------------------------------
// The ghost rule
//------------------------------------------------------------------------------------

// Two circles overlap if their centres are closer than their radii added together.
// Squared on both sides, so no square root is needed. Balls in the hole don't count.
bool Match::OverlapsAnotherBall(const PlayerState& player) const
{
    for (const PlayerState& other : m_players)
    {
        if (&other == &player || other.finished) continue;
        const float reach = player.ball->GetRadius() + other.ball->GetRadius();
        if (Vector2DistanceSqr(player.ball->GetPosition(), other.ball->GetPosition()) < reach * reach) return true;
    }
    return false;
}

// A ghost is on the ball layer but doesn't bounce off it: everything except BallLayer.
// (~BallLayer flips the bits, so it's "every bit except 2"; & keeps only bits that are in both.)
void Match::SetGhost(PlayerState& player, bool ghost)
{
    player.ghost = ghost;
    m_physics.SetLayers(player.ball->GetBody(), BallLayer, ghost ? (AllLayers & ~BallLayer) : AllLayers);
}

void Match::UpdateGhosts()
{
    for (PlayerState& player : m_players)
        if (player.ghost && !OverlapsAnotherBall(player)) SetGhost(player, false);
}

//------------------------------------------------------------------------------------
// Setting up physics
//------------------------------------------------------------------------------------

// Four thick walls just outside the level's edges
void Match::AddEdgeWalls()
{
    const Rectangle b = m_level.GetBounds();
    const float t = EdgeThickness;

    CollisionShape across;   // above and below
    across.kind = CollisionShape::Kind::Box;
    across.halfSize = Vector2{ b.width / 2.0f + t, t / 2.0f };

    CollisionShape upright;  // left and right
    upright.kind = CollisionShape::Kind::Box;
    upright.halfSize = Vector2{ t / 2.0f, b.height / 2.0f + t };

    const float midX = b.x + b.width / 2.0f;
    const float midY = b.y + b.height / 2.0f;
    m_physics.AddBody(BodyType::Static, across, Vector2{ midX, b.y - t / 2.0f });
    m_physics.AddBody(BodyType::Static, across, Vector2{ midX, b.y + b.height + t / 2.0f });
    m_physics.AddBody(BodyType::Static, upright, Vector2{ b.x - t / 2.0f, midY });
    m_physics.AddBody(BodyType::Static, upright, Vector2{ b.x + b.width + t / 2.0f, midY });
}

// Each actor says what body it wants (GetCollision); the match makes it and remembers it on the actor.
// Done once, when the level starts. (Bullets, the only actors spawned later, don't have bodies.)
void Match::AddBodies()
{
    for (auto& actor : m_level.GetActors())
    {
        const Collision collision = actor->GetCollision();
        if (collision.type != BodyType::None)
            actor->SetBody(m_physics.AddBody(collision.type, collision.shape, actor->GetPosition(), actor->GetAngle()));
    }
}

//------------------------------------------------------------------------------------
// Time
//------------------------------------------------------------------------------------

// The screen hands over however long the frame took. The match turns that into whole fixed steps;
// the leftover waits for the next frame.
void Match::Update(float frameTime)
{
    m_unsimulated += frameTime;
    while (m_unsimulated >= FixedStep)
    {
        Step();
        m_unsimulated -= FixedStep;
    }
}

void Match::Step()
{
	TickActors();           // move actors and collect their events
    StepPhysics();          // move physics bodies and handle collisions/overlaps
    Settle();               // stop balls that are taking too long once the shooter's ball has stopped
    Deliver();              // deliver events
	RemoveDestroyed();      // remove actors that left the level or were destroyed
}

// Every actor takes its turn, then the match collects what each one announced
void Match::TickActors()
{
    for (auto& actor : m_level.GetActors())
    {
        actor->Tick(FixedStep);
        for (const Event& event : actor->TakeEvents()) Publish(event);
    }
}

// Physics happens once for the whole level, between the actors deciding where they go (Tick)
// and the rules reacting to what happened (Deliver). Anything it finds out is announced as an event.
void Match::StepPhysics()
{
    // 1. The ground and pulls act on every ball still in play (not in the hole)
    for (PlayerState& player : m_players)
        if (!player.finished) PushBall(*player.ball);

    // 2. Obstacles that slide or spin moved themselves in Tick: their bodies follow
    for (auto& actor : m_level.GetActors())
        if (actor->GetBody() != 0 && actor->GetCollision().type == BodyType::Kinematic)
            m_physics.MoveTo(actor->GetBody(), actor->GetPosition(), actor->GetAngle(), FixedStep);

    // 3. Box2D moves the balls: bounces off walls, obstacles, turrets (and later, each other)
    if (m_physics.Step(FixedStep)) Publish(Event{ EventType::BallHitWall, Current().ball->GetPosition() });

    // 4. Every ball catches up with its body
    for (PlayerState& player : m_players)
    {
        Ball& ball = *player.ball;
        ball.SetPosition(m_physics.GetPosition(ball.GetBody()));
        ball.SetAngle(m_physics.GetAngle(ball.GetBody()));
        ball.m_velocity = m_physics.GetVelocity(ball.GetBody());
    }
    UpdateGhosts();   // positions are final for this step: a ghost that has cleared every ball turns solid

    // 5. Bullets: a ray along the path each one flew this step. It stops at the first thing it
    //    touches. (Bullets have no body: a ray can't skip through a thin wall the way a small fast body can.)
    for (auto& actor : m_level.GetActors())
    {
        Bullet* bullet = dynamic_cast<Bullet*>(actor.get());
        if (bullet == nullptr || bullet->IsDestroyed()) continue;

        const Vector2 to = bullet->GetPosition();
        const Vector2 from = Vector2Subtract(to, Vector2Scale(bullet->GetVelocity(), FixedStep));
        const RayHit hit = m_physics.CastRay(from, to);
        if (!hit.hit) continue;

        bullet->Destroy();
        for (const PlayerState& player : m_players)
            if (hit.body == player.ball->GetBody())
                Publish(Event{ EventType::BallHitByBullet, hit.point, 0.0f, 0.0f, player.ball });
    }
}

// The ground acts on a ball: grip while it slides (that's where topspin and backspin take
// effect), rolling friction once it rolls. Also when it's resting: a moving obstacle can push it.
// Slopes push it downhill before friction, so on a gentle slope friction holds it still.
// Actors that pull (black holes) pull it after friction, so friction can never hold it: inside
// a pull the ball keeps moving until it's swallowed. Both change its roll as much as its speed:
// it rolls, it doesn't slide.
void Match::PushBall(Ball& ball)
{
    const Vector2 position = ball.GetPosition();
    const SurfaceInfo& ground = GetSurfaceInfo(m_level.SurfaceAt(position));
    const Vector2 downhill = Vector2Scale(m_level.GetHills().SlopeAt(position), -Config::SlopeStrength * FixedStep);
    Vector2 velocity = Vector2Add(ball.m_velocity, downhill);
    ball.m_roll = Vector2Add(ball.m_roll, downhill);
    spinPhysics::RollOnGround(velocity, ball.m_roll, ground.grip, ground.friction, FixedStep);

    // Side spin bends the path. Velocity and roll turn together, so the ball keeps rolling instead of skidding.
    const float turn = spinPhysics::CurveStep(ball.m_curve, Vector2Length(velocity) * FixedStep, Config::SpinCurveLength);
    velocity = Vector2Rotate(velocity, turn);
    ball.m_roll = Vector2Rotate(ball.m_roll, turn);

    Vector2 pull = { 0, 0 };
    for (const auto& actor : m_level.GetActors())
        if (actor.get() != &ball) pull = Vector2Add(pull, actor->PullAt(position));
    pull = Vector2Scale(pull, FixedStep);
    velocity = Vector2Add(velocity, pull);
    ball.m_roll = Vector2Add(ball.m_roll, pull);
    SetBallVelocity(ball, velocity);
}

// Remove destroyed actors (and their bodies), and anything that has left the level (except the ball)
void Match::RemoveDestroyed()
{
    const Rectangle bounds = m_level.GetBounds();
    for (auto& actor : m_level.GetActors())
    {
        if (FindPlayer(actor.get()) == nullptr && !CheckCollisionPointRec(actor->GetPosition(), bounds)) actor->Destroy();
        if (actor->IsDestroyed() && actor->GetBody() != 0)
        {
            m_physics.RemoveBody(actor->GetBody());
            actor->SetBody(0);
        }
    }
    m_level.RemoveDestroyed();
}

//------------------------------------------------------------------------------------
// The shot and the ball
//------------------------------------------------------------------------------------
void Match::LaunchBall(int player, Vector2 direction, float power, Vector2 strike)
{
    if (!CanShoot(player)) return;   // the match protects its own rules

    PlayerState& shooter = m_players[player];
    Ball& ball = *shooter.ball;

    // The cue gives the ball its speed, its topspin or backspin, and its side spin, all from one push
    const spinPhysics::Strike hit = spinPhysics::StrikeBall(direction, Config::MaxShotSpeed * power, strike, ball.GetRadius());
    SetBallVelocity(ball, hit.velocity);
    ball.m_roll = hit.roll;
    ball.m_curve = spinPhysics::StartCurve(strike.x, Config::SpinCurveTurn * DEG2RAD, Config::SpinCurveLength);
    m_physics.SetSpin(ball.GetBody(), hit.sideSpin);
    ball.m_inPlay = true;

    if (m_mode == Mode::Classic) m_state = State::Moving;   // chaos has no turns: everyone keeps playing
    shooter.strokes++;
    shooter.shotStart = ball.GetPosition();

    Publish(Event{ EventType::ShotFired, ball.GetPosition(), power, 0.0f, &ball });
    Deliver();   // straight away, so the turrets' schedule starts with the shot
}

void Match::SetBallVelocity(Ball& ball, Vector2 velocity)
{
    m_physics.SetVelocity(ball.GetBody(), velocity);
    ball.m_velocity = velocity;
}

void Match::StopBall(Ball& ball)
{
    SetBallVelocity(ball, Vector2{ 0, 0 });
    ball.m_roll = Vector2{ 0, 0 };
    ball.m_curve = 0.0f;
    m_physics.SetSpin(ball.GetBody(), 0.0f);
    ball.m_inPlay = false;
}

void Match::PlaceBall(PlayerState& player, Vector2 position)
{
    Ball& ball = *player.ball;
    StopBall(ball);
    m_physics.SetPosition(ball.GetBody(), position);
    ball.SetPosition(position);

    // Put down on top of another ball (usually at the tee): it passes through balls until it's clear
    if (OverlapsAnotherBall(player)) SetGhost(player, true);
}

//------------------------------------------------------------------------------------
// Rules and events
//------------------------------------------------------------------------------------
void Match::ApplyRules(const Event& event)
{
        if (event.type == EventType::TurretFired)   // the turret asked; the match decides what a shot creates
        {
            m_level.Spawn<Bullet>(event.position, event.angle, event.strength);
            return;
        }

        // Every other rule is about one ball: find whose it is
        PlayerState* player = FindPlayer(event.actor);
        if (player == nullptr) return;
        Ball& ball = *player->ball;

        switch (event.type)
        {

        case EventType::BallStopped:   // the ball says it's still: make it exactly still, and end a rolling shot
            StopBall(ball);
            EndShotIfAllStill();
            break;

        case EventType::BallInHole:
            if (player->finished) break;   // only counts once
            StopBall(ball);
            player->finished = true;
            m_physics.SetLayers(ball.GetBody(), 0, 0);   // on no layer, bounces off nothing: it can't block the hole

            if (std::all_of(m_players.begin(), m_players.end(), [](const PlayerState& p) { return p.finished; }))
            {
                m_state = State::Won;
                // Only a one-player game saves a best. Submit returns true if it beat the saved best
                // (it also unlocks the next level in the menu).
                if (m_players.size() == 1) m_newBest = m_scores.Submit(m_levelNumber, player->strokes);
                Publish(Event{ EventType::ShotEnded, ball.GetPosition() });
            }
            else EndShotIfAllStill();
            break;

        case EventType::BallInBlackHole:
            // Back to its start. +1 stroke only if it was swallowed during its own shot (not knocked in).
            if (ball.IsInPlay()) player->strokes++;
            PlaceBall(*player, player->start);
            EndShotIfAllStill();
            break;

        case EventType::BallHitByBullet:
            if (!ball.IsInPlay()) break;   // only a ball rolling from its own shot (turrets don't hit waiting balls)

            // +1 penalty stroke, the bullets go, and back to where this player last shot from
            player->strokes++;
            for (auto& actor : m_level.GetActors())
                if (dynamic_cast<Bullet*>(actor.get()) != nullptr) actor->Destroy();
            PlaceBall(*player, player->shotStart);
            EndShotIfAllStill();
            break;

        default:
            break;
        }
    }

// The shot is over once nothing is rolling, and the next player's turn starts.
// If the shooter is done but other balls are still rolling, start the settle timer.
void Match::EndShotIfAllStill()
{
    if (m_state != State::Moving) return;

    bool allStill = true;
    for (const PlayerState& player : m_players)
        if (!player.ball->IsStill()) allStill = false;

    if (!allStill)
    {
        const PlayerState& shooter = Current();
        if (!m_settling && (shooter.finished || shooter.ball->IsStill())) m_settling = 0.0f;
        return;
    }

    m_settling.reset();   // empty again: not waiting
    m_state = State::Aiming;
    NextTurn();
    Publish(Event{ EventType::ShotEnded, Current().ball->GetPosition() });
}

// Counts while the settle timer runs. When it reaches SettleTime, every ball still out on the
// course stops where it is, which ends the shot.
void Match::Settle()
{
    if (!m_settling) return;

    *m_settling += FixedStep;
    if (*m_settling < SettleTime) return;

    for (PlayerState& player : m_players)
        if (!player.finished) StopBall(*player.ball);
    EndShotIfAllStill();
}

// The next player after the current one whose ball isn't in the hole. Counting up to
// the player count comes back round to the current player, so one player keeps the turn.
void Match::NextTurn()
{
    const int count = GetPlayerCount();
    for (int step = 1; step <= count; ++step)
    {
        const int next = (m_current + step) % count;
        if (!m_players[next].finished) { m_current = next; return; }
    }
}

// Every event goes to: the rules first, then every actor that listens, then the listeners outside.
// Counted by index, because the rules can add events (ShotEnded) and actors (bullets) on the way.
void Match::Deliver()
{
    for (size_t e = 0; e < m_pending.size(); ++e)
    {
        const Event event = m_pending[e];   // a copy: Publish can grow the list
        ApplyRules(event);

        auto& actors = m_level.GetActors();
        for (size_t a = 0; a < actors.size(); ++a)
            if (auto* listener = dynamic_cast<EventListener*>(actors[a].get())) listener->OnEvent(event);

        for (EventListener* listener : m_listeners) listener->OnEvent(event);
    }
    m_pending.clear();
}