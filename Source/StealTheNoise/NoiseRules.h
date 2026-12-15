#pragma once
namespace Noise
{
enum class Cue : unsigned char { Ready, Held, Cooldown };
enum class Station : unsigned char { Source, Decoy, Key, Exit, None };
enum class Effect : unsigned char { NoChange, Captured, Planted, KeyTaken, Escaped, RoundReset, SourceReady };
struct Rules
{
    static constexpr int NoPlayer = -1;
    static constexpr double HoldSeconds = 20.0;
    static constexpr double CooldownSeconds = 6.0;
    static constexpr double ResetSeconds = 5.0;
    Cue Phase = Cue::Ready;
    int Carrier = NoPlayer;
    int KeyOwner = NoPlayer;
    int Winner = NoPlayer;
    double CueUntil = 0.0;
    double ResetAt = 0.0;
    bool CanRing() const { return Phase == Cue::Ready && Winner == NoPlayer; }
    Effect Advance(double now)
    {
        if (Winner != NoPlayer && now >= ResetAt) { *this = Rules{}; return Effect::RoundReset; }
        if (Phase != Cue::Ready && now >= CueUntil)
        {
            Phase = Cue::Ready; Carrier = NoPlayer; CueUntil = 0.0; return Effect::SourceReady;
        }
        return Effect::NoChange;
    }
    void Depart(int id)
    {
        if (id < 0) return;
        if (Carrier == id) { Phase = Cue::Ready; Carrier = NoPlayer; CueUntil = 0.0; }
        if (KeyOwner == id) KeyOwner = NoPlayer;
    }
    Effect Interact(int id, Station where, double now)
    {
        Advance(now);
        if (id < 0 || Winner != NoPlayer) return Effect::NoChange;
        if (where == Station::Source && Phase == Cue::Ready)
        {
            Phase = Cue::Held; Carrier = id; CueUntil = now + HoldSeconds; return Effect::Captured;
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
            Winner = id; ResetAt = now + ResetSeconds; return Effect::Escaped;
        }
        return Effect::NoChange;
    }
};
}
