#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Character.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "TimerManager.h"
#include "NoiseRules.h"
#include "NoiseGameMode.generated.h"
class UAudioComponent;
class UCameraComponent;
class APlayerController;

UCLASS()
class ANoiseArena : public AActor
{
    GENERATED_BODY()
public:
    ANoiseArena();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;
    void Interact(APlayerController* Controller);
    void UseLift(APlayerController* Controller);
    int32 SecondsLeft() const;
    void Depart(int32 PlayerId);
    Noise::Station Nearest(const APawn* Pawn) const;
    FString Prompt(Noise::Station Station, int32 PlayerId) const;
    FString Status(int32 PlayerId) const;
private:
    Noise::Rules State;
    Noise::Listener LocalListener;
    FGuid MatchId;
    uint32 NextEvent = 0;
    void EmitChime(Noise::Station At);
    double NextBell = 0.0;
    Noise::Lift Lift;
    UPROPERTY(Replicated) double Deadline = 0.0;
    UPROPERTY(Replicated) bool bTimedOut = false;
    UPROPERTY(Replicated) uint8 LiftFloor = 0;
    UPROPERTY(Replicated) uint8 CuePhase = 0;
    UPROPERTY(Replicated) int32 CarrierId = -1;
    UPROPERTY(Replicated) int32 KeyId = -1;
    UPROPERTY(Replicated) int32 WinnerId = -1;
    UPROPERTY(Transient) TObjectPtr<UAudioComponent> SourceAudio = nullptr;
    UPROPERTY(Transient) TObjectPtr<UAudioComponent> DecoyAudio = nullptr;
    void PublishState();
    bool UpdateRound(double Now);
    UFUNCTION(NetMulticast, Reliable) void MulticastChime(uint8 PositionIndex, uint32 Serial, FGuid Origin);
    UFUNCTION(NetMulticast, Reliable) void MulticastSilence(bool bEndRound);
};

UCLASS()
class ANoiseCharacter : public ACharacter
{
    GENERATED_BODY()
public:
    ANoiseCharacter();
    virtual void SetupPlayerInputComponent(UInputComponent* Input) override;
private:
    UPROPERTY(VisibleAnywhere) TObjectPtr<UCameraComponent> Camera;
    Noise::InputBudget InputBudget;
    bool AcceptAction();
#if !UE_BUILD_SHIPPING
    FTimerHandle ProbeTimer;
    int32 ProbeCount = 0;
    int32 Requests = 0;
    int32 Accepted = 0;
    void RunProbe();
#endif
    void Forward(float Value);
    void Right(float Value);
    void UseStation();
    void RideLift();
    UFUNCTION(Server, Reliable) void ServerRideLift();
    UFUNCTION(Server, Reliable) void ServerUseStation();
};

UCLASS()
class ANoiseHUD : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
};

UCLASS()
class ANoiseGameMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    ANoiseGameMode();
    virtual void InitGame(const FString& MapName, const FString& Options, FString& Error) override;
    virtual void PreLogin(const FString& Options, const FString& Address, const FUniqueNetIdRepl& UniqueId, FString& ErrorMessage) override;
    virtual FString InitNewPlayer(APlayerController* NewPlayerController, const FUniqueNetIdRepl& UniqueId, const FString& Options, const FString& Portal) override;
    virtual void Logout(AController* Exiting) override;
};
