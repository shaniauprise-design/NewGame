#pragma once
#include <map>
namespace Noise
{
enum class Cue : unsigned char { Ready, Held, Cooldown };
enum class Station : unsigned char { Source, Decoy, Key, Exit, Lounge, None };
enum class Effect : unsigned char { NoChange, Captured, Planted, Armed, LoungePlayed, KeyTaken, Escaped, RoundReset, SourceReady, RoundTimedOut };
enum class LiftAction { Blocked, Call, Ride };
struct Lift
{
    static constexpr double Cooldown = 1.25;
    int Floor = 0;
    double AvailableAt = 0;
    LiftAction Request(int from, double now) const
    {
        if (from < 0 || from > 1 || now < AvailableAt) return LiftAction::Blocked;
        return from == Floor ? LiftAction::Ride : LiftAction::Call;
    }
    void Complete(int from, double now)
    {
        const auto action = Request(from,now);
        if (action == LiftAction::Blocked) return;
        Floor = action == LiftAction::Ride ? 1-from : from;
        AvailableAt = now + Cooldown;
    }
};
// Shared by E and F for one possessed pawn. Only server world time feeds this gate.
struct InputBudget
{
    static constexpr double Capacity = 4.0;
    static constexpr double PerSecond = 8.0;
    double Tokens = Capacity;
    double Last = 0.0;
    bool Allow(double now)
    {
        if (now < Last) return false;
        Tokens += (now - Last) * PerSecond;
        Last = now;
        if (Tokens > Capacity) Tokens = Capacity;
        if (Tokens < 1.0) return false;
        Tokens -= 1.0;
        return true;
    }
};

// A listener belongs to one arena instance. Events are ordered on that actor's channel.
struct Listener
{
    unsigned LastEvent = 0;
    bool Accept(unsigned serial, Station at)
    {
        if (at != Station::Source && at != Station::Decoy && at != Station::Lounge) return false;
        if (serial <= LastEvent) return false;
        LastEvent = serial;
        return true;
    }
};

struct Rules
{
    static constexpr int NoPlayer = -1;
    static constexpr double DelaySeconds = 4.0;
    double PlayAt = 0.0;
    static constexpr double HoldSeconds = 20.0;
    static constexpr double CooldownSeconds = 6.0;
    static constexpr double ResetSeconds = 5.0;
    Cue Phase = Cue::Ready;
    int Carrier = NoPlayer;
    int KeyOwner = NoPlayer;
    int Winner = NoPlayer;
    double CueUntil = 0.0;
    double ResetAt = 0.0;
    static constexpr double RoundSeconds = 90;
    double Deadline = 0;
    unsigned Round = 0;
    bool TimedOut = false;
    std::map<int,int> Wins;
    bool RoundOver() const { return TimedOut || Winner != NoPlayer; }
    bool CanRing() const { return Phase == Cue::Ready && !RoundOver(); }
    int Score(int id) const { auto i = Wins.find(id); return i == Wins.end() ? 0 : i->second; }
    void Start(double now) {
        Phase = Cue::Ready; Carrier = KeyOwner = Winner = NoPlayer; PlayAt = CueUntil = ResetAt = 0;
        TimedOut = false; Deadline = now + RoundSeconds; ++Round;
    }
    Effect Advance(double now)
    {
        if (!Round) Start(now);
        if (RoundOver()) {
            if (now >= ResetAt) { Start(now); return Effect::RoundReset; }
            return Effect::NoChange;
        }
        if (now >= Deadline) {
            TimedOut = true; ResetAt = now + ResetSeconds; Phase = Cue::Ready;
            Carrier = KeyOwner = NoPlayer; PlayAt = CueUntil = 0; return Effect::RoundTimedOut;
        }
        if (PlayAt > 0 && now >= PlayAt && now < CueUntil)
        {
            PlayAt = 0;
            return Effect::LoungePlayed;
        }
        if (Phase != Cue::Ready && now >= CueUntil)
        {
            Phase = Cue::Ready; Carrier = NoPlayer; PlayAt = CueUntil = 0.0; return Effect::SourceReady;
        }
        return Effect::NoChange;
    }
    void Depart(int id)
    {
        if (id < 0) return;
        if (Carrier == id) { Phase = Cue::Ready; Carrier = NoPlayer; CueUntil = 0.0; }
        if (KeyOwner == id) KeyOwner = NoPlayer;
        Wins.erase(id);
    }
    Effect Interact(int id, Station where, double now, int liftFloor = 0)
    {
        if (id < 0) return Effect::NoChange;
        auto clock = Advance(now);
        if (clock == Effect::RoundTimedOut || clock == Effect::RoundReset || clock == Effect::LoungePlayed) return clock;
        if (RoundOver()) return Effect::NoChange;
        if (where == Station::Source && liftFloor == 0 && Phase == Cue::Ready)
        {
            Phase = Cue::Held; Carrier = id; CueUntil = now + HoldSeconds; return Effect::Captured;
        }
        if (where == Station::Lounge && Phase == Cue::Held && Carrier == id)
        {
            Carrier = NoPlayer;
            Phase = Cue::Cooldown;
            PlayAt = now + DelaySeconds;
            CueUntil = PlayAt + CooldownSeconds;
            return Effect::Armed;
        }
        if (where == Station::Decoy && Phase == Cue::Held && Carrier == id)
        {
            Phase = Cue::Cooldown; Carrier = NoPlayer; CueUntil = now + CooldownSeconds; return Effect::Planted;
        }
        if (where == Station::Key && KeyOwner == NoPlayer)
        {
            KeyOwner = id; return Effect::KeyTaken;
        }
        if (where == Station::Exit && KeyOwner == id)
        {
            PlayAt = 0; Winner = id; ++Wins[id]; ResetAt = now + ResetSeconds; return Effect::Escaped;
        }
        return Effect::NoChange;
    }
};
}
