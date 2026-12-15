#include "../Source/StealTheNoise/NoiseRules.h"
#include <cassert>
#include "../Source/StealTheNoise/SoundPalette.h"
#include <initializer_list>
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
    {
        Rules r; r.Start(100);
        assert(r.Round == 1 && r.Deadline == 190);
        assert(r.Interact(1, Station::Key, 180) == Effect::KeyTaken);
        assert(r.Interact(1, Station::Exit, 190) == Effect::RoundTimedOut);
        assert(!r.CanRing() && r.Winner == Rules::NoPlayer && r.Score(1) == 0);
        assert(r.Interact(1, Station::Key, 194.99) == Effect::NoChange);
        assert(r.Advance(195) == Effect::RoundReset && r.Round == 2);
        assert(r.Interact(1, Station::Key, 196) == Effect::KeyTaken);
        assert(r.Interact(1, Station::Exit, 197) == Effect::Escaped && r.Score(1) == 1);
        assert(r.Advance(202) == Effect::RoundReset && r.Score(1) == 1);
        assert(r.Interact(1, Station::Key, 203) == Effect::KeyTaken);
        assert(r.Interact(1, Station::Exit, 204) == Effect::Escaped && r.Score(1) == 2);
        r.Depart(1); assert(r.Score(1) == 0);
    }
    {
        Lift lift;
        assert(lift.Request(-1,0)==LiftAction::Blocked);
        assert(lift.Request(1,0)==LiftAction::Call);
        lift.Complete(1,0);
        assert(lift.Floor==1 && lift.Request(1,1)==LiftAction::Blocked);
        assert(lift.Request(1,1.25)==LiftAction::Ride);
        // A failed engine teleport doesn't call Complete and must not change floor.
        assert(lift.Floor==1 && lift.Request(1,1.3)==LiftAction::Ride);
        lift.Complete(1,1.3);
        assert(lift.Floor==0 && lift.Request(0,1.31)==LiftAction::Blocked);
    }
    {
        Rules r;
        Lift lift;
        r.Start(0);
        lift.Complete(1, 1); // Rival calls from upstairs.
        assert(r.Interact(7, Station::Source, 2, lift.Floor) == Effect::NoChange);
        lift.Complete(0, 3);
        assert(r.Interact(7, Station::Source, 3, lift.Floor) == Effect::Captured);
        assert(lift.Request(0, 4.25) == LiftAction::Ride);
        lift.Complete(0, 4.25);
        assert(!r.CanRing() && lift.Floor == 1);
        assert(r.Interact(8, Station::Decoy, 5, lift.Floor) == Effect::NoChange);
        assert(r.Interact(7, Station::Decoy, 6, lift.Floor) == Effect::Planted);
        lift.Complete(1, 7);
        assert(r.Interact(7, Station::Key, 8, lift.Floor) == Effect::KeyTaken);
        assert(r.Interact(8, Station::Key, 8, lift.Floor) == Effect::NoChange);
        lift.Complete(0, 10);
        assert(r.Interact(7, Station::Exit, 11, lift.Floor) == Effect::Escaped);
        assert(r.Advance(16) == Effect::RoundReset && r.Score(7) == 1 && r.CanRing());
    }
    {
        Rules duel;
        duel.Start(0);
        assert(duel.Interact(7, Station::Key, 1) == Effect::KeyTaken);
        assert(duel.Interact(7, Station::Source, 2) == Effect::Captured);
        assert(duel.Interact(8, Station::Lounge, 3) == Effect::NoChange);
        assert(duel.Interact(7, Station::Lounge, 4) == Effect::Armed);
        assert(duel.Interact(7, Station::Decoy, 5) == Effect::NoChange);
        assert(duel.Advance(7.999) == Effect::NoChange && !duel.CanRing());
        assert(duel.Advance(8) == Effect::LoungePlayed);
        assert(duel.Advance(8) == Effect::NoChange && !duel.CanRing());
        assert(duel.Advance(14) == Effect::SourceReady && duel.CanRing());
        assert(duel.Interact(7, Station::Exit, 15) == Effect::Escaped);
        assert(duel.Advance(20) == Effect::RoundReset && duel.Score(7) == 1);
        assert(duel.Interact(8, Station::Source, 100) == Effect::Captured);
        assert(duel.Interact(8, Station::Lounge, 108) == Effect::Armed);
        assert(duel.Advance(110) == Effect::RoundTimedOut && duel.PlayAt == 0);
        assert(duel.Advance(115) == Effect::RoundReset);
        assert(duel.Interact(8, Station::Source, 116) == Effect::Captured);
        assert(duel.Interact(8, Station::Lounge, 117) == Effect::Armed);
        assert(duel.Interact(7, Station::Key, 118) == Effect::KeyTaken);
        assert(duel.Interact(7, Station::Exit, 119) == Effect::Escaped && duel.PlayAt == 0);
        assert(duel.Advance(121) == Effect::NoChange);
        assert(duel.Advance(124) == Effect::RoundReset);
        assert(duel.Interact(8, Station::Source, 125) == Effect::Captured);
        assert(duel.Interact(8, Station::Lounge, 145) == Effect::NoChange);
    }
    for (auto cue : {NoiseAudio::Cue::Chime, NoiseAudio::Cue::Footstep, NoiseAudio::Cue::Ambience})
    {
        const int n=NoiseAudio::Samples(cue);
        assert(NoiseAudio::Sample(cue,0)==0 && NoiseAudio::Sample(cue,n-1)==0);
        std::int64_t energy=0;
        for (int i=0;i<n;++i)
        {
            const auto pcm=NoiseAudio::Sample(cue,i);
            assert(pcm==NoiseAudio::Sample(cue,i)); assert(pcm>-30000 && pcm<30000);
            energy+=std::int64_t(pcm)*pcm;
        }
        assert(energy>0);
    }
    std::cout << "PASS: round deadline and draws, persistent scores, lift call/ride, deterministic audio PCM\n";
    std::cout << "PASS: capture/plant ownership, mute and cooldown, expiry, disconnect, contested key, escape, reset\n";
}
