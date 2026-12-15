#include "../Source/StealTheNoise/NoiseRules.h"
#include <cassert>
#include <iostream>
using namespace Noise;

int main()
{
    {
        Rules r;
        assert(r.CanRing());
        assert(r.Interact(11, Station::Source, 10) == Effect::Captured);
        assert(!r.CanRing() && r.Carrier == 11);
        assert(r.Interact(22, Station::Source, 11) == Effect::NoChange);
        assert(r.Interact(22, Station::Decoy, 12) == Effect::NoChange);
        assert(r.Interact(11, Station::Decoy, 15) == Effect::Planted);
        assert(r.Phase == Cue::Cooldown && !r.CanRing());
        assert(r.Interact(11, Station::Decoy, 16) == Effect::NoChange);
        assert(r.Advance(20.99) == Effect::NoChange && !r.CanRing());
        assert(r.Advance(21) == Effect::SourceReady && r.CanRing());
    }
    {
        Rules r;
        assert(r.Interact(1, Station::Source, 0) == Effect::Captured);
        assert(r.Interact(1, Station::Decoy, 20) == Effect::NoChange);
        assert(r.CanRing() && r.Carrier == Rules::NoPlayer);
        assert(r.Interact(2, Station::Source, 20) == Effect::Captured);
        r.Depart(2);
        assert(r.CanRing());
    }
    {
        Rules r;
        assert(r.Interact(1, Station::Exit, 1) == Effect::NoChange);
        assert(r.Interact(-1, Station::Key, 2) == Effect::NoChange);
        assert(r.Interact(1, Station::Key, 3) == Effect::KeyTaken);
        assert(r.Interact(2, Station::Key, 3) == Effect::NoChange);
        assert(r.Interact(2, Station::Exit, 3) == Effect::NoChange);
        assert(r.Interact(1, Station::Exit, 4) == Effect::Escaped);
        assert(!r.CanRing() && r.Winner == 1);
        assert(r.Interact(2, Station::Key, 8.99) == Effect::NoChange);
        assert(r.Advance(9) == Effect::RoundReset);
        assert(r.CanRing() && r.KeyOwner == Rules::NoPlayer && r.Winner == Rules::NoPlayer);
        assert(r.Interact(2, Station::Key, 10) == Effect::KeyTaken);
        r.Depart(2);
        assert(r.Interact(1, Station::Key, 11) == Effect::KeyTaken);
    }
    std::cout << "PASS: capture/plant ownership, mute and cooldown, expiry, disconnect, contested key, escape, reset\n";
}
