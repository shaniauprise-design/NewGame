#pragma once
#include "CoreMinimal.h"
namespace NoiseHotel
{
    struct FModule { const TCHAR* Name; FVector Center; FVector SizeCm; };
    inline constexpr double UpperDeck = 360.0;
    inline constexpr int32 StepCount = 15;
    inline constexpr double Riser = 24.0;
    inline constexpr double Tread = 52.0;
    inline constexpr double StairStartY = -620.0;
    static_assert(StepCount * Riser == UpperDeck);
    inline const FModule Modules[] =
    {
        {TEXT("GroundSlab"), FVector(0,0,-30), FVector(2400,1600,60)},
        {TEXT("UpperSlab"), FVector(-255,0,335), FVector(1890,1600,50)},
        {TEXT("UpperLanding"), FVector(945,480,335), FVector(510,640,50)},
        {TEXT("WestWall"), FVector(-1180,0,355), FVector(40,1600,710)},
        {TEXT("EastWall"), FVector(1180,0,355), FVector(40,1600,710)},
        {TEXT("NorthWall"), FVector(0,780,355), FVector(2400,40,710)},
        {TEXT("SouthWall"), FVector(0,-780,355), FVector(2400,40,710)},
        {TEXT("StairwellGuard"), FVector(670,-320,415), FVector(40,960,110)},
        {TEXT("LowerLiftBack"), FVector(-850,470,130), FVector(220,28,260)},
        {TEXT("UpperLiftBack"), FVector(-390,470,490), FVector(220,28,260)},
        {TEXT("ListeningDivider"), FVector(-664,-275,510), FVector(380,18,300)},
        {TEXT("RadioCabinet"), FVector(-650,-693,408), FVector(268,88,96)},
        {TEXT("Banquette"), FVector(-1083,-541,395), FVector(125,343,70)},
        {TEXT("LowerScreen"), FVector(-650,100,130), FVector(45,360,260)},
        {TEXT("UpperScreen"), FVector(-170,100,490), FVector(45,330,260)}
    };
    // Source, planted decoy, key, exit, listening room. Positions are in Unreal centimeters.
    inline const FVector Stations[] = {
        FVector(-850,330,115), FVector(-390,330,475),
        FVector(-270,-375,115), FVector(520,560,475), FVector(-650,-639,475)
    };
    inline const FVector Starts[] = { FVector(-460,-180,114), FVector(490,-180,114) };
    inline const FVector LiftArrivals[] = { FVector(-850,180,114), FVector(-390,180,474) };
}
