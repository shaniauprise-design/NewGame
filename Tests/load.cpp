#include "../Source/StealTheNoise/NoiseRules.h"
#include <array>
#include <cassert>
#include <chrono>
#include <iostream>
#include <vector>

using namespace Noise;
struct Duel
{
    Rules state;
    Lift lift;
    std::array<InputBudget,2> budgets;
    std::array<Listener,2> listeners;
    unsigned serial = 0;
    void broadcast(Station station)
    {
        ++serial;
        for (auto& listener : listeners)
        {
            assert(listener.Accept(serial,station));
            assert(!listener.Accept(serial,station));
            assert(!listener.Accept(serial-1,station));
            assert(!listener.Accept(serial+1,Station::Exit));
        }
    }
};

int main()
{
    constexpr int count = 512;
    constexpr int frames = 640;
    constexpr int burst = 16;
    std::vector<Duel> games(count);
    unsigned admitted = 0;
    const auto start = std::chrono::steady_clock::now();
    for (int frame=0; frame<frames; ++frame)
    {
        const double now = frame / 64.0;
        for (int index=0; index<count; ++index)
        {
            auto& game = games[index];
            const int carrier = index % 2;
            const auto transition = game.state.Advance(now);
            if (frame==320 && carrier==0)
            {
                assert(transition==Effect::LoungePlayed);
                game.broadcast(Station::Lounge);
            }
            else assert(transition==Effect::NoChange);
            for (int slot=0; slot<2; ++slot)
            {
                auto& budget = game.budgets[slot];
                for (int n=0; n<burst; ++n)
                {
                    if (!budget.Allow(now)) continue;
                    ++admitted;
                    if ((frame/8+n)%2==0)
                        assert(game.state.Interact(slot,Station::None,now)==Effect::NoChange);
                    else
                        assert(game.lift.Request(-1,now)==LiftAction::Blocked);
                }
            }
            if (frame==0)
            {
                game.broadcast(Station::Source);
                assert(game.state.Interact(carrier,Station::Source,now)==Effect::Captured);
                assert(game.state.Interact(1-carrier,Station::Lounge,now)==Effect::NoChange);
                game.lift.Complete(0,now);
            }
            if (frame==64)
            {
                assert(game.lift.Floor==1);
                if (carrier==0)
                    assert(game.state.Interact(carrier,Station::Lounge,now)==Effect::Armed);
                else
                {
                    assert(game.state.Interact(carrier,Station::Decoy,now)==Effect::Planted);
                    game.broadcast(Station::Decoy);
                }
            }
            if (frame==384)
            {
                assert(game.state.Interact(carrier,Station::Key,now)==Effect::KeyTaken);
                assert(game.state.Interact(1-carrier,Station::Exit,now)==Effect::NoChange);
                assert(game.state.Interact(carrier,Station::Exit,now)==Effect::Escaped);
            }
        }
    }
    for (int i=0; i<count; ++i)
    {
        auto& game=games[i];
        assert(game.serial==2 && game.state.Score(i%2)==1 && game.state.Score(1-i%2)==0);
        assert(game.state.Advance(11)==Effect::RoundReset);
        assert(game.state.PlayAt==0 && game.state.Carrier==Rules::NoPlayer);
    }
    const auto elapsed=std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count();
    constexpr unsigned attempts=count*2*burst*frames;
    assert(admitted==count*2*(4+79));
    std::cout << "PASS single-thread simulation: " << count << " isolated rule objects, "
              << attempts << " input checks, " << admitted << " admitted, " << attempts-admitted
              << " rejected, " << count*4 << " listener deliveries, " << elapsed << " seconds\n";
}
