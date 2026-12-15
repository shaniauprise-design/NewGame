#include "NoiseGameMode.h"
#include "HotelLayout.h"
#include "HotelFinish.generated.inl"
#include "Components/InstancedStaticMeshComponent.h"
#include "Materials/MaterialInterface.h"
#include "SoundPalette.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerStart.h"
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
#include "CollisionQueryParams.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"
#include "Misc/PackageName.h"
#include "UObject/UObjectGlobals.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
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
    const auto& Points = NoiseHotel::Stations;
    const TCHAR* Labels[] = {TEXT("G   /   LIFT"), TEXT("01   /   LIFT"), TEXT("CONCIERGE"), TEXT("SERVICE EXIT"), TEXT("LISTENING ROOM")};
    const FColor Colors[] = {FColor(250,177,50), FColor(80,183,255), FColor(255,84,94), FColor(84,244,157), FColor(242,198,133)};
    static_assert(UE_ARRAY_COUNT(Points) == UE_ARRAY_COUNT(Labels));
    static_assert(UE_ARRAY_COUNT(Points) == UE_ARRAY_COUNT(Colors));
#if !UE_SERVER
    template <typename AssetType>
    AssetType* LoadHotelAsset(const FString& ObjectPath)
    {
        // On a clean checkout the material commandlet runs before any hotel packages exist.
        const FString PackageName = FPackageName::ObjectPathToPackageName(ObjectPath);
        if (!FPackageName::DoesPackageExist(PackageName)) return nullptr;
        return LoadObject<AssetType>(nullptr, *ObjectPath);
    }
#endif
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
        return Mesh;
    };
#if !UE_SERVER
    TArray<UInstancedStaticMeshComponent*> Finishes;
    for (const TCHAR* Name : HotelFinish::Names)
    {
        auto* Batch = CreateDefaultSubobject<UInstancedStaticMeshComponent>(FName(*FString::Printf(TEXT("Finish_%s"), Name)));
        Batch->SetupAttachment(GetRootComponent());
        Batch->SetStaticMesh(Cube.Object);
        Batch->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Batch->SetCanEverAffectNavigation(false);
        const FString Path = FString::Printf(TEXT("/Game/Hotel/Finishes/M_NS_%s.M_NS_%s"), Name, Name);
        if (auto* Material = LoadHotelAsset<UMaterialInterface>(Path))
            Batch->SetMaterial(0, Material);
        Finishes.Add(Batch);
    }
    for (const auto& Piece : HotelFinish::Pieces)
        Finishes[Piece.Finish]->AddInstance(FTransform(FQuat::Identity, Piece.Center, Piece.Size / 100.0));
    int32 LightIndex = 0;
    for (const auto& Fixture : HotelFinish::Lights)
    {
        auto* Light = CreateDefaultSubobject<UPointLightComponent>(FName(*FString::Printf(TEXT("Practical%d"), LightIndex++)));
        Light->SetupAttachment(GetRootComponent());
        Light->SetRelativeLocation(Fixture.Center);
        Light->SetMobility(EComponentMobility::Movable);
        Light->SetIntensityUnits(ELightUnits::Lumens);
        Light->SetUseTemperature(true);
        Light->SetTemperature(Fixture.Kelvin);
        Light->SetIntensity(Fixture.Lumens);
        Light->SetAttenuationRadius(Fixture.Radius);
        Light->SetSourceRadius(8.f);
    }
#endif
    for (const auto& Module : NoiseHotel::Modules)
    {
        auto* Structure = Box(Module.Name, Module.Center, Module.SizeCm / 100.0, true);
        if (FCString::Strcmp(Module.Name, TEXT("Banquette")) == 0 || FCString::Strcmp(Module.Name, TEXT("RadioCabinet")) == 0)
            Structure->SetVisibility(false);
#if !UE_SERVER
        Structure->SetMaterial(0, Finishes[FCString::Strstr(Module.Name,TEXT("Slab")) ? 3 : 2]->GetMaterial(0));
#endif
    }
    auto* DeskCollision = Box(TEXT("ConciergeCollision"), FVector(-270,-375,46), FVector(1.24,.56,.92), true);
    DeskCollision->SetVisibility(false);
    for (int32 Step = 0; Step < NoiseHotel::StepCount; ++Step)
    {
        const double Height = (Step + 1) * NoiseHotel::Riser;
        Box(*FString::Printf(TEXT("ServiceStep%02d"), Step),
            FVector(905, NoiseHotel::StairStartY + (Step + 0.5) * NoiseHotel::Tread, Height / 2.0),
            FVector(4.30, NoiseHotel::Tread / 100.0, Height / 100.0), true);
    }
    #if !UE_SERVER
    for (int32 I = 0; I < static_cast<int32>(UE_ARRAY_COUNT(Points)); ++I)
    {
        auto* Marker = Box(*FString::Printf(TEXT("Marker%d"), I), Points[I] - FVector(0, 0, I == 2 ? 19 : 0), I == 2 ? FVector(.086,.054,.008) : FVector(.16,.06,.29), false);
        if (I == static_cast<int32>(Noise::Station::Lounge)) Marker->SetVisibility(false);
        const TCHAR* PropPath = I < 2 ? TEXT("/Game/Hotel/Props/SM_Hotel_CallPanel_01.SM_Hotel_CallPanel_01")
            : I == 2 ? TEXT("/Game/Hotel/Props/SM_Hotel_Keycard_01.SM_Hotel_Keycard_01") : nullptr;
        UStaticMesh* Prop = PropPath ? LoadHotelAsset<UStaticMesh>(PropPath) : nullptr;
        if (Prop)
        {
            Marker->SetStaticMesh(Prop);
            Marker->SetRelativeScale3D(FVector::OneVector);
        }
        else
        {
            Marker->SetMaterial(0, Finishes[4]->GetMaterial(0));
        }
        auto* Sign = CreateDefaultSubobject<UTextRenderComponent>(FName(*FString::Printf(TEXT("Sign%d"), I)));
        Sign->SetupAttachment(GetRootComponent());
        Sign->SetRelativeLocation(Points[I] + FVector(0, 0, 28));
        Sign->SetRelativeRotation(FRotator(0, I == static_cast<int32>(Noise::Station::Lounge) ? 90 : -90, 0));
        Sign->SetText(FText::FromString(Labels[I]));
        Sign->SetHorizontalAlignment(EHTA_Center);
        Sign->SetTextRenderColor(Colors[I]);
        Sign->SetWorldSize(12.f);
    }
    #endif
}

void ANoiseArena::BeginPlay()
{
    Super::BeginPlay();
    if (HasAuthority())
    {
        const double Now = GetWorld()->GetTimeSeconds();
        MatchId = FGuid::NewGuid();
        UE_LOG(LogTemp, Display, TEXT("NoiseArena ready match=%s"), *MatchId.ToString());
        State.Start(Now); NextBell = Now + 4.0; PublishState();
    }
    else SetActorTickEnabled(false);
}

void ANoiseArena::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (!HasAuthority()) return;
    const double Now = GetWorld()->GetTimeSeconds();
    UpdateRound(Now);
    if (State.CanRing() && LiftFloor == 0 && Now >= NextBell) { NextBell = Now + OriginalInterval; EmitChime(Noise::Station::Source); }
}

bool ANoiseArena::UpdateRound(double Now)
{
    const auto Transition = State.Advance(Now);
    if (Transition == Noise::Effect::NoChange) return false;
    if (Transition == Noise::Effect::LoungePlayed)
    {
        EmitChime(Noise::Station::Lounge);
        return false;
    }
    if (Transition == Noise::Effect::RoundTimedOut) MulticastSilence(true);
    if (Transition == Noise::Effect::RoundReset)
    {
        Lift = Noise::Lift{}; LiftFloor = 0;
        int32 Index = static_cast<int32>(State.Round % UE_ARRAY_COUNT(NoiseHotel::Starts));
        for (auto It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
        {
            APlayerController* PC = It->Get();
            if (PC && PC->GetPawn())
            {
                const FRotator Facing(0,90,0);
                if (PC->GetPawn()->TeleportTo(NoiseHotel::Starts[Index++ % UE_ARRAY_COUNT(NoiseHotel::Starts)], Facing))
                {
                    PC->SetControlRotation(Facing);
                    PC->ClientSetRotation(Facing, false);
                }
            }
        }
    }
    NextBell = Now + 2.0; PublishState(); ForceNetUpdate();
    return Transition == Noise::Effect::RoundReset;
}

Noise::Station ANoiseArena::Nearest(const APawn* Pawn) const
{
    if (!Pawn) return Noise::Station::None;
    const FVector Position = Pawn->GetActorLocation();
    FCollisionQueryParams Query;
    Query.AddIgnoredActor(Pawn);
    Noise::Station Result = Noise::Station::None;
    double Best = Reach * Reach;
    for (int32 I = 0; I < static_cast<int32>(UE_ARRAY_COUNT(Points)); ++I)
    {
        if (FMath::Abs(Position.Z - Points[I].Z) > 140.0) continue;
        const double Distance = FVector::DistSquared(Position, Points[I]);
        if (Distance < Best && !GetWorld()->LineTraceTestByChannel(Pawn->GetPawnViewLocation(), Points[I], ECC_Visibility, Query)) { Best = Distance; Result = static_cast<Noise::Station>(I); }
    }
    return Result;
}

void ANoiseArena::Interact(APlayerController* Controller)
{
    if (!HasAuthority() || !Controller || !Controller->GetPawn()) return;
    const double Now = GetWorld()->GetTimeSeconds();
    if (UpdateRound(Now)) return;
    const auto Where = Nearest(Controller->GetPawn());
    const int32 Id = PlayerId(Controller);
    const auto Effect = State.Interact(Id, Where, Now, Lift.Floor);
    if (Effect == Noise::Effect::Escaped)
        if (auto* PS = Controller->GetPlayerState<APlayerState>()) PS->SetScore(static_cast<float>(State.Score(Id)));
    PublishState();
    if (Effect == Noise::Effect::Captured || Effect == Noise::Effect::Escaped)
        MulticastSilence(Effect == Noise::Effect::Escaped);
    if (Effect == Noise::Effect::Planted) EmitChime(Noise::Station::Decoy);
}
void ANoiseArena::UseLift(APlayerController* Controller)
{
    if (!HasAuthority() || !Controller || !Controller->GetPawn()) return;
    const double Now = GetWorld()->GetTimeSeconds();
    if (UpdateRound(Now) || State.RoundOver()) return;
    const auto Near = Nearest(Controller->GetPawn());
    if (Near != Noise::Station::Source && Near != Noise::Station::Decoy) return;
    const uint8 From = Near == Noise::Station::Source ? 0 : 1;
    const auto Move = Lift.Request(From, Now);
    if (Move == Noise::LiftAction::Blocked) return;
    if (Move == Noise::LiftAction::Ride)
    {
        const uint8 To = 1 - From;
        if (!Controller->GetPawn()->TeleportTo(NoiseHotel::LiftArrivals[To], FRotator(0,-90,0))) return;
        Controller->SetControlRotation(FRotator(0,-90,0));
        Controller->ClientSetRotation(FRotator(0,-90,0), false);
    }
    Lift.Complete(From, Now);
    LiftFloor = static_cast<uint8>(Lift.Floor);
    if (LiftFloor == 0 && State.CanRing()) { EmitChime(Noise::Station::Source); NextBell = Now + OriginalInterval; }
    ForceNetUpdate();
}
int32 ANoiseArena::SecondsLeft() const
{
    const UWorld* World = GetWorld();
    if (!World) return 0;
    const auto* GS = World->GetGameState();
    const double Now = GS ? GS->GetServerWorldTimeSeconds() : World->GetTimeSeconds();
    return FMath::Max(0, FMath::CeilToInt(static_cast<float>(Deadline - Now)));
}
void ANoiseArena::Depart(int32 Id)
{
    if (HasAuthority()) { State.Depart(Id); PublishState(); }
}
void ANoiseArena::PublishState()
{
    const uint8 NewPhase = static_cast<uint8>(State.Phase);
    if (CuePhase == NewPhase && CarrierId == State.Carrier && KeyId == State.KeyOwner && WinnerId == State.Winner && bTimedOut == State.TimedOut && Deadline == State.Deadline) return;
    CuePhase = NewPhase; CarrierId = State.Carrier; KeyId = State.KeyOwner; WinnerId = State.Winner;
    bTimedOut = State.TimedOut; Deadline = State.Deadline;
    ForceNetUpdate();
}
void ANoiseArena::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const
{
    Super::GetLifetimeReplicatedProps(Out);
    DOREPLIFETIME(ANoiseArena, CuePhase); DOREPLIFETIME(ANoiseArena, CarrierId);
    DOREPLIFETIME(ANoiseArena, KeyId); DOREPLIFETIME(ANoiseArena, WinnerId);
    DOREPLIFETIME(ANoiseArena, Deadline); DOREPLIFETIME(ANoiseArena, bTimedOut); DOREPLIFETIME(ANoiseArena, LiftFloor);
}

void ANoiseArena::MulticastSilence_Implementation(bool bEndRound)
{
    if (IsValid(SourceAudio)) SourceAudio->DestroyComponent();
    SourceAudio = nullptr;
    if (bEndRound)
    {
        if (IsValid(DecoyAudio)) DecoyAudio->DestroyComponent();
        DecoyAudio = nullptr;
    }
}
void ANoiseArena::EmitChime(Noise::Station At)
{
    ++NextEvent;
    UE_LOG(LogTemp, Display, TEXT("NoiseEmit match=%s id=%u station=%d"), *MatchId.ToString(), NextEvent, static_cast<int32>(At));
    MulticastChime(static_cast<uint8>(At), NextEvent, MatchId);
}
void ANoiseArena::MulticastChime_Implementation(uint8 PositionIndex, uint32 Serial, FGuid Origin)
{
    if (GetNetMode() == NM_DedicatedServer) return;
    const auto At = static_cast<Noise::Station>(PositionIndex);
    if (!LocalListener.Accept(Serial, At)) return;
    const bool bDecoy = At != Noise::Station::Source;
    if (!bDecoy && IsValid(SourceAudio)) SourceAudio->DestroyComponent();
    auto* Audio = NewObject<UAudioComponent>(this);
    auto* Wave = NewObject<USoundWaveProcedural>(Audio);
    constexpr int32 Rate = NoiseAudio::Rate;
    constexpr int32 Samples = NoiseAudio::Samples(NoiseAudio::Cue::Chime);
    Wave->SetSampleRate(Rate); Wave->NumChannels = 1;
    TArray<int16> PCM;
    PCM.SetNumUninitialized(Samples);
    for (int32 I = 0; I < Samples; ++I) PCM[I] = NoiseAudio::Sample(NoiseAudio::Cue::Chime, I);
    Wave->QueueAudio(reinterpret_cast<const uint8*>(PCM.GetData()), Samples * sizeof(int16));
    Audio->SetAutoActivate(false);
    Audio->bAllowSpatialization = true;
    Audio->bOverrideAttenuation = true;
    Audio->AttenuationOverrides.bSpatialize = true;
    Audio->AttenuationOverrides.bAttenuate = true;
    Audio->AttenuationOverrides.AttenuationShapeExtents = FVector(230,0,0);
    Audio->AttenuationOverrides.FalloffDistance = 1800;
    Audio->SetSound(Wave);
    Audio->RegisterComponent();
    Audio->SetWorldLocation(Points[PositionIndex]);
    Audio->Play();
    UE_LOG(LogTemp, Display, TEXT("NoisePlayback match=%s id=%u station=%d"), *Origin.ToString(), Serial, static_cast<int32>(PositionIndex));
    if (bDecoy) DecoyAudio = Audio;
    else SourceAudio = Audio;
    FTimerHandle Cleanup;
    GetWorldTimerManager().SetTimer(Cleanup, FTimerDelegate::CreateWeakLambda(Audio, [Audio]() { Audio->DestroyComponent(); }), 1.1f, false);
}

FString ANoiseArena::Prompt(Noise::Station Station, int32 Id) const
{
    if (bTimedOut || WinnerId >= 0 || Id < 0) return FString();
    switch (Station)
    {
        case Noise::Station::Source: return FString(CuePhase == 0 && LiftFloor == 0 ? TEXT("[E] Capture chime") : TEXT("Original chime unavailable")) + (LiftFloor == 0 ? TEXT("   [F] Ride up") : TEXT("   [F] Call lift"));
        case Noise::Station::Decoy: return FString(CarrierId == Id ? TEXT("[E] Plant chime") : TEXT("Decoy location")) + (LiftFloor == 1 ? TEXT("   [F] Ride down") : TEXT("   [F] Call lift"));
        case Noise::Station::Lounge: return CarrierId == Id ? TEXT("[E] Set radio chime (4 second delay)") : TEXT("Listening room radio");
        case Noise::Station::Key: return KeyId < 0 ? TEXT("[E] Take keycard") : TEXT("Keycard already taken");
        case Noise::Station::Exit: return KeyId == Id ? TEXT("[E] Escape") : TEXT("Keycard required");
        default: return FString();
    }
}
FString ANoiseArena::Status(int32 Id) const
{
    if (bTimedOut) return TEXT("Time ran out. Draw. Resetting...");
    if (WinnerId >= 0) return WinnerId == Id ? TEXT("You escaped. Resetting...") : TEXT("Rival escaped. Resetting...");
    FString Result = KeyId >= 0 ? (KeyId == Id ? TEXT("You have the keycard. Get to the exit.") : TEXT("A rival has the keycard.")) : TEXT("Find the keycard and reach the exit.");
    if (CarrierId >= 0 && CarrierId == Id) Result += TEXT("  |  Chime held. Plant at upper lift or set the radio south of it.");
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
#if !UE_BUILD_SHIPPING
    if (GetNetMode() == NM_Client && FParse::Param(FCommandLine::Get(), TEXT("NoiseProbe")))
        GetWorldTimerManager().SetTimer(ProbeTimer, this, &ANoiseCharacter::RunProbe, .05f, true);
#endif
    Input->BindAxis(TEXT("MoveForward"), this, &ANoiseCharacter::Forward);
    Input->BindAxis(TEXT("MoveRight"), this, &ANoiseCharacter::Right);
    Input->BindAxis(TEXT("Turn"), static_cast<APawn*>(this), &APawn::AddControllerYawInput);
    Input->BindAxis(TEXT("LookUp"), static_cast<APawn*>(this), &APawn::AddControllerPitchInput);
    Input->BindAction(TEXT("Interact"), IE_Pressed, this, &ANoiseCharacter::UseStation);
    Input->BindAction(TEXT("UseLift"), IE_Pressed, this, &ANoiseCharacter::RideLift);
}
void ANoiseCharacter::Forward(float Value) { AddMovementInput(GetActorForwardVector(), Value); }
void ANoiseCharacter::Right(float Value) { AddMovementInput(GetActorRightVector(), Value); }
void ANoiseCharacter::UseStation() { ServerUseStation(); }
void ANoiseCharacter::RideLift() { ServerRideLift(); }
#if !UE_BUILD_SHIPPING
void ANoiseCharacter::RunProbe()
{
    if (!IsLocallyControlled() || ProbeCount >= 400)
    {
        GetWorldTimerManager().ClearTimer(ProbeTimer);
        return;
    }
    if (++ProbeCount % 2 == 0) UseStation();
    else RideLift();
    if (ProbeCount == 400) UE_LOG(LogTemp, Display, TEXT("NoiseProbe sent=400"));
}
#endif
bool ANoiseCharacter::AcceptAction()
{
    if (!HasAuthority() || !GetController() || GetController()->GetPawn() != this) return false;
    const int32 Id = PlayerId(GetController());
    if (Id < 0) return false;
    const bool Allowed = InputBudget.Allow(GetWorld()->GetTimeSeconds());
#if !UE_BUILD_SHIPPING
    ++Requests;
    if (Allowed) ++Accepted;
    if (Requests == 400)
        UE_LOG(LogTemp, Display, TEXT("NoiseBudget player=%d received=%d allowed=%d"), Id, Requests, Accepted);
#endif
    return Allowed;
}
void ANoiseCharacter::ServerRideLift_Implementation()
{
    if (!AcceptAction()) return;
    if (auto* Arena = ArenaFor(GetWorld())) Arena->UseLift(Cast<APlayerController>(GetController()));
}
void ANoiseCharacter::ServerUseStation_Implementation()
{
    if (!AcceptAction()) return;
    if (auto* Arena = ArenaFor(GetWorld())) Arena->Interact(Cast<APlayerController>(GetController()));
}

void ANoiseHUD::DrawHUD()
{
    Super::DrawHUD();
    auto* PC = GetOwningPlayerController();
    auto* Arena = ArenaFor(GetWorld());
    if (!Canvas || !Arena || !PC || !PC->GetPawn()) return;
    const int32 Id = PlayerId(PC);
    const auto* PS = PC->GetPlayerState<APlayerState>();
    DrawText(FString::Printf(TEXT("STEAL THE NOISE   |   %ds   |   Escapes %d   |   WASD / mouse / E / F"),
        Arena->SecondsLeft(), PS ? FMath::RoundToInt(PS->GetScore()) : 0), FLinearColor::White, 25.f, 24.f);
    DrawText(Arena->Status(Id), FLinearColor::White, 25.f, 50.f);
    const FString Action = Arena->Prompt(Arena->Nearest(PC->GetPawn()), Id);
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
    for (const auto& Pos : NoiseHotel::Starts)
        GetWorld()->SpawnActor<APlayerStart>(Pos, FRotator(0,90,0));
}
void ANoiseGameMode::PreLogin(const FString& Options, const FString& Address, const FUniqueNetIdRepl& UniqueId, FString& ErrorMessage)
{
    Super::PreLogin(Options, Address, UniqueId, ErrorMessage);
    if (ErrorMessage.IsEmpty() && GetWorld()->GetNumPlayerControllers() >= static_cast<int32>(UE_ARRAY_COUNT(NoiseHotel::Starts)))
        ErrorMessage = TEXT("Hotel duel full");
}
FString ANoiseGameMode::InitNewPlayer(APlayerController* NewPlayerController, const FUniqueNetIdRepl& UniqueId, const FString& Options, const FString& Portal)
{
    // Recheck after controller creation in case two connections passed PreLogin together.
    int32 Others = 0;
    for (auto It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
        if (It->Get() && It->Get() != NewPlayerController) ++Others;
    if (Others >= static_cast<int32>(UE_ARRAY_COUNT(NoiseHotel::Starts))) return TEXT("Hotel duel full");
    return Super::InitNewPlayer(NewPlayerController, UniqueId, Options, Portal);
}
void ANoiseGameMode::Logout(AController* Exiting)
{
    if (auto* Arena = ArenaFor(GetWorld())) Arena->Depart(PlayerId(Exiting));
    Super::Logout(Exiting);
}
