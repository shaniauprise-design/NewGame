#include "NoiseGameMode.h"
#include "Camera/CameraComponent.h"
#include "Components/AudioComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/InputComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/Canvas.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "Net/UnrealNetwork.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundWaveProcedural.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
    constexpr double Reach = 240.0;
    constexpr double OriginalInterval = 7.0;
    const FVector Points[] = {
        FVector(-850, 330, 115), FVector(850, 330, 115),
        FVector(0, -360, 115), FVector(0, 620, 115)
    };
    const TCHAR* Labels[] = {TEXT("ORIGINAL"), TEXT("DECOY"), TEXT("KEYCARD"), TEXT("EXIT")};
    const FColor Colors[] = {FColor(250,177,50), FColor(80,183,255), FColor(255,84,94), FColor(84,244,157)};
    ANoiseArena* ArenaFor(UWorld* World)
    {
        if (!World) return nullptr;
        for (TActorIterator<ANoiseArena> It(World); It; ++It) return *It;
        return nullptr;
    }
    int32 PlayerId(const AController* Controller)
    {
        const APlayerState* PS = Controller ? Controller->GetPlayerState<APlayerState>() : nullptr;
        return PS ? PS->GetPlayerId() : Noise::Rules::NoPlayer;
    }
}

ANoiseArena::ANoiseArena()
{
    bReplicates = true;
    bAlwaysRelevant = true;
    PrimaryActorTick.bCanEverTick = true;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
    auto Box = [this](const TCHAR* Name, const FVector& Pos, const FVector& Scale, bool bCollides)
    {
        auto* Mesh = CreateDefaultSubobject<UStaticMeshComponent>(FName(Name));
        Mesh->SetupAttachment(GetRootComponent());
        Mesh->SetStaticMesh(Cube.Object);
        Mesh->SetRelativeLocation(Pos);
        Mesh->SetRelativeScale3D(Scale);
        Mesh->SetCollisionProfileName(bCollides ? TEXT("BlockAll") : TEXT("NoCollision"));
    };
    Box(TEXT("Floor"), FVector(0, 0, -50), FVector(24, 16, 1), true);
    Box(TEXT("WestWall"), FVector(-1180, 0, 150), FVector(.4, 16, 3), true);
    Box(TEXT("EastWall"), FVector(1180, 0, 150), FVector(.4, 16, 3), true);
    Box(TEXT("NorthWall"), FVector(0, 780, 150), FVector(24, .4, 3), true);
    Box(TEXT("SouthWall"), FVector(0, -780, 150), FVector(24, .4, 3), true);
    Box(TEXT("SightBlocker"), FVector(0, 80, 125), FVector(1.6, 4, 2.5), true);
    for (int32 I = 0; I < UE_ARRAY_COUNT(Points); ++I)
    {
        Box(*FString::Printf(TEXT("Marker%d"), I), Points[I] - FVector(0, 0, 75), FVector(.8,.8,.8), false);
        auto* Sign = CreateDefaultSubobject<UTextRenderComponent>(FName(*FString::Printf(TEXT("Sign%d"), I)));
        Sign->SetupAttachment(GetRootComponent());
        Sign->SetRelativeLocation(Points[I] + FVector(0, 0, 28));
        Sign->SetRelativeRotation(FRotator(0, -90, 0));
        Sign->SetText(FText::FromString(Labels[I]));
        Sign->SetHorizontalAlignment(EHTA_Center);
        Sign->SetTextRenderColor(Colors[I]);
        Sign->SetWorldSize(28.f);
        auto* Light = CreateDefaultSubobject<UPointLightComponent>(FName(*FString::Printf(TEXT("Light%d"), I)));
        Light->SetupAttachment(GetRootComponent());
        Light->SetRelativeLocation(Points[I] + FVector(0, 0, 225));
        Light->SetLightColor(FLinearColor(Colors[I]));
        Light->SetIntensity(3300.f);
        Light->SetAttenuationRadius(1050.f);
    }
}

void ANoiseArena::BeginPlay()
{
    Super::BeginPlay();
    if (HasAuthority()) NextBell = GetWorld()->GetTimeSeconds() + 4.0;
    else SetActorTickEnabled(false);
}

void ANoiseArena::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (!HasAuthority()) return;
    const double Now = GetWorld()->GetTimeSeconds();
    if (State.Advance(Now) != Noise::Effect::NoChange) { NextBell = Now + 2.0; PublishState(); }
    if (State.CanRing() && Now >= NextBell) { NextBell = Now + OriginalInterval; MulticastChime(false); }
}

Noise::Station ANoiseArena::Nearest(const FVector& Position)
{
    Noise::Station Result = Noise::Station::None;
    double Best = Reach * Reach;
    for (int32 I = 0; I < UE_ARRAY_COUNT(Points); ++I)
    {
        const double Distance = FVector::DistSquared(Position, Points[I]);
        if (Distance < Best) { Best = Distance; Result = static_cast<Noise::Station>(I); }
    }
    return Result;
}

void ANoiseArena::Interact(APlayerController* Controller)
{
    if (!HasAuthority() || !Controller || !Controller->GetPawn()) return;
    const auto Where = Nearest(Controller->GetPawn()->GetActorLocation());
    const auto Effect = State.Interact(PlayerId(Controller), Where, GetWorld()->GetTimeSeconds());
    PublishState();
    if (Effect == Noise::Effect::Captured || Effect == Noise::Effect::Escaped) MulticastSilenceSource();
    if (Effect == Noise::Effect::Planted) MulticastChime(true);
}
void ANoiseArena::Depart(int32 Id)
{
    if (HasAuthority()) { State.Depart(Id); PublishState(); }
}
void ANoiseArena::PublishState()
{
    const uint8 NewPhase = static_cast<uint8>(State.Phase);
    if (CuePhase == NewPhase && CarrierId == State.Carrier && KeyId == State.KeyOwner && WinnerId == State.Winner) return;
    CuePhase = NewPhase; CarrierId = State.Carrier; KeyId = State.KeyOwner; WinnerId = State.Winner;
    ForceNetUpdate();
}
void ANoiseArena::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const
{
    Super::GetLifetimeReplicatedProps(Out);
    DOREPLIFETIME(ANoiseArena, CuePhase); DOREPLIFETIME(ANoiseArena, CarrierId);
    DOREPLIFETIME(ANoiseArena, KeyId); DOREPLIFETIME(ANoiseArena, WinnerId);
}

void ANoiseArena::MulticastSilenceSource_Implementation()
{
    if (IsValid(SourceAudio)) SourceAudio->DestroyComponent();
    SourceAudio = nullptr;
}
void ANoiseArena::MulticastChime_Implementation(bool bDecoy)
{
    if (GetNetMode() == NM_DedicatedServer) return;
    if (!bDecoy && IsValid(SourceAudio)) SourceAudio->DestroyComponent();
    auto* Audio = NewObject<UAudioComponent>(this);
    auto* Wave = NewObject<USoundWaveProcedural>(Audio);
    constexpr int32 Rate = 24000;
    constexpr int32 Samples = 19200;
    Wave->SetSampleRate(Rate); Wave->NumChannels = 1;
    TArray<int16> PCM;
    PCM.SetNumUninitialized(Samples);
    for (int32 I = 0; I < Samples; ++I)
    {
        const double T = static_cast<double>(I) / Rate;
        const double Bell = FMath::Sin(2.0 * UE_DOUBLE_PI * 784.0 * T) + 0.46 * FMath::Sin(2.0 * UE_DOUBLE_PI * 1174.66 * T);
        const double Envelope = FMath::Min(1.0, T * 220.0) * FMath::Exp(-6.5 * T) * FMath::Min(1.0, (0.8 - T) * 35.0);
        PCM[I] = static_cast<int16>(Bell * Envelope * 10500.0);
    }
    Wave->QueueAudio(reinterpret_cast<const uint8*>(PCM.GetData()), Samples * sizeof(int16));
    Audio->bAutoActivate = false;
    Audio->bOverrideAttenuation = true;
    Audio->AttenuationOverrides.bSpatialize = true;
    Audio->AttenuationOverrides.bAttenuate = true;
    Audio->AttenuationOverrides.AttenuationShapeExtents = FVector(230,0,0);
    Audio->AttenuationOverrides.FalloffDistance = 1800;
    Audio->SetSound(Wave);
    Audio->RegisterComponent();
    Audio->SetWorldLocation(Points[bDecoy ? 1 : 0]);
    Audio->Play();
    if (!bDecoy) SourceAudio = Audio;
    FTimerHandle Cleanup;
    GetWorldTimerManager().SetTimer(Cleanup, FTimerDelegate::CreateWeakLambda(Audio, [Audio]() { Audio->DestroyComponent(); }), 1.1f, false);
}

FString ANoiseArena::Prompt(Noise::Station Station, int32 Id) const
{
    if (WinnerId >= 0 || Id < 0) return FString();
    switch (Station)
    {
        case Noise::Station::Source: return CuePhase == 0 ? TEXT("[E] Capture chime") : TEXT("Original chime unavailable");
        case Noise::Station::Decoy: return CarrierId == Id ? TEXT("[E] Plant chime") : TEXT("Decoy location");
        case Noise::Station::Key: return KeyId < 0 ? TEXT("[E] Take keycard") : TEXT("Keycard already taken");
        case Noise::Station::Exit: return KeyId == Id ? TEXT("[E] Escape") : TEXT("Keycard required");
        default: return FString();
    }
}
FString ANoiseArena::Status(int32 Id) const
{
    if (WinnerId >= 0) return WinnerId == Id ? TEXT("You escaped. Resetting...") : TEXT("Rival escaped. Resetting...");
    FString Result = KeyId >= 0 ? (KeyId == Id ? TEXT("You have the keycard. Get to the exit.") : TEXT("A rival has the keycard.")) : TEXT("Find the keycard and reach the exit.");
    if (CarrierId >= 0 && CarrierId == Id) Result += TEXT("  |  Chime held.");
    return Result;
}

ANoiseCharacter::ANoiseCharacter()
{
    bReplicates = true;
    Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("FirstPerson"));
    Camera->SetupAttachment(GetCapsuleComponent());
    Camera->SetRelativeLocation(FVector(0,0,54));
    Camera->bUsePawnControlRotation = true;
    bUseControllerRotationYaw = true;
    GetCharacterMovement()->MaxWalkSpeed = 420.f;
    GetCharacterMovement()->bOrientRotationToMovement = false;
    auto* Marker = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("RivalMarker"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Mesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    Marker->SetupAttachment(GetCapsuleComponent());
    Marker->SetStaticMesh(Mesh.Object);
    Marker->SetRelativeScale3D(FVector(.55,.55,1.75));
    Marker->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Marker->SetOwnerNoSee(true);
}
void ANoiseCharacter::SetupPlayerInputComponent(UInputComponent* Input)
{
    Super::SetupPlayerInputComponent(Input);
    Input->BindAxis(TEXT("MoveForward"), this, &ANoiseCharacter::Forward);
    Input->BindAxis(TEXT("MoveRight"), this, &ANoiseCharacter::Right);
    Input->BindAxis(TEXT("Turn"), this, &APawn::AddControllerYawInput);
    Input->BindAxis(TEXT("LookUp"), this, &APawn::AddControllerPitchInput);
    Input->BindAction(TEXT("Interact"), IE_Pressed, this, &ANoiseCharacter::UseStation);
}
void ANoiseCharacter::Forward(float Value) { AddMovementInput(GetActorForwardVector(), Value); }
void ANoiseCharacter::Right(float Value) { AddMovementInput(GetActorRightVector(), Value); }
void ANoiseCharacter::UseStation() { ServerUseStation(); }
void ANoiseCharacter::ServerUseStation_Implementation()
{
    if (auto* Arena = ArenaFor(GetWorld())) Arena->Interact(Cast<APlayerController>(GetController()));
}

void ANoiseHUD::DrawHUD()
{
    Super::DrawHUD();
    auto* PC = GetOwningPlayerController();
    auto* Arena = ArenaFor(GetWorld());
    if (!Canvas || !Arena || !PC || !PC->GetPawn()) return;
    const int32 Id = PlayerId(PC);
    DrawText(TEXT("STEAL THE NOISE   |   WASD / mouse / E"), FLinearColor::White, 25.f, 24.f);
    DrawText(Arena->Status(Id), FLinearColor::White, 25.f, 50.f);
    const FString Action = Arena->Prompt(ANoiseArena::Nearest(PC->GetPawn()->GetActorLocation()), Id);
    if (!Action.IsEmpty()) DrawText(Action, FLinearColor(1.f,.75f,.2f), 25.f, 78.f);
    DrawRect(FLinearColor::White, Canvas->ClipX * .5f - 2.f, Canvas->ClipY * .5f - 2.f, 4.f, 4.f);
}
ANoiseGameMode::ANoiseGameMode()
{
    DefaultPawnClass = ANoiseCharacter::StaticClass(); HUDClass = ANoiseHUD::StaticClass();
}
void ANoiseGameMode::InitGame(const FString& MapName, const FString& Options, FString& Error)
{
    Super::InitGame(MapName, Options, Error);
    if (!ArenaFor(GetWorld())) GetWorld()->SpawnActor<ANoiseArena>(FVector::ZeroVector, FRotator::ZeroRotator);
}
void ANoiseGameMode::HandleStartingNewPlayer_Implementation(APlayerController* PC)
{
    if (!PC || PC->GetPawn()) return;
    const FVector Pos((SpawnIndex++ % 2 == 0) ? -580 : 580, -120, 114);
    RestartPlayerAtTransform(PC, FTransform(FRotator(0, 90, 0), Pos));
}
void ANoiseGameMode::Logout(AController* Exiting)
{
    if (auto* Arena = ArenaFor(GetWorld())) Arena->Depart(PlayerId(Exiting));
    Super::Logout(Exiting);
}
