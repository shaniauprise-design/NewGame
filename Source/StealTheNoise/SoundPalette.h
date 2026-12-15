#pragma once
#include <cmath>
#include <cstdint>
namespace NoiseAudio
{
inline constexpr int Rate = 24000;
inline constexpr double Tau = 6.2831853071795864769;
enum class Cue { Chime, Footstep, Ambience };
inline constexpr int Samples(Cue c) { return c == Cue::Chime ? 19200 : c == Cue::Footstep ? 10800 : 57600; }
inline double Osc(double hz, double t) { return std::sin(Tau * hz * t); }
inline double NoiseAt(std::uint32_t i)
{
    i ^= i >> 16; i *= 0x7feb352du; i ^= i >> 15; i *= 0x846ca68bu; i ^= i >> 16;
    return (double(i & 0xffffu) / 32767.5) - 1.0;
}
inline double Decay(double t, double start, double fall, double rise)
{
    const double u = t - start;
    return u <= 0.0 ? 0.0 : (1.0 - std::exp(-rise * u)) * std::exp(-fall * u);
}
inline std::int16_t Sample(Cue c, int i)
{
    const int count = Samples(c);
    if (i <= 0 || i >= count - 1) return 0;
    const double t = double(i) / Rate;
    double tail = double(count - 1 - i) / Rate * 40.0;
    if (tail > 1.0) tail = 1.0;
    double value;
    if (c == Cue::Chime)
        value = .40 * Decay(t,0,5.8,260) * (Osc(784,t) + .37*Osc(1174.7,t) + .13*Osc(2051,t));
    else if (c == Cue::Footstep)
    {
        const std::uint32_t bucket = std::uint32_t(i / 8);
        const double frac = double(i % 8) / 8.0;
        const double grit = (1.0-frac)*NoiseAt(bucket)+frac*NoiseAt(bucket+1);
        value = .33*Decay(t,.028,33,215)*(Osc(83,t)+.52*grit)+.15*Decay(t,.103,27,135)*(Osc(124,t)+.82*grit);
    }
    else value = std::sin(3.141592653589793*t/2.4)*(.085*Osc(58,t)+.035*Osc(116,t)+.025*Osc(231,t)*Osc(.81,t));
    return static_cast<std::int16_t>(value * tail * 30000.0);
}
}
