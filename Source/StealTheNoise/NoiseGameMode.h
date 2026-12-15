#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Character.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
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
    void Depart(int32 PlayerId);
    static Noise::Station Nearest(const FVector& Position);
    FString Prompt(Noise::Station Station, int32 PlayerId) const;
    FString Status(int32 PlayerId) const;
private:
    Noise::Rules State;
    double NextBell = 0.0;
    UPROPERTY(Replicated) uint8 CuePhase = 0;
    UPROPERTY(Replicated) int32 CarrierId = -1;
    UPROPERTY(Replicated) int32 KeyId = -1;
    UPROPERTY(Replicated) int32 WinnerId = -1;
    UPROPERTY(Transient) TObjectPtr<UAudioComponent> SourceAudio = nullptr;
    void PublishState();
    UFUNCTION(NetMulticast, Reliable) void MulticastChime(bool bDecoy);
    UFUNCTION(NetMulticast, Reliable) void MulticastSilenceSource();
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
    void Forward(float Value);
    void Right(float Value);
    void UseStation();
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
    virtual void HandleStartingNewPlayer_Implementation(APlayerController* NewPlayer) override;
    virtual void Logout(AController* Exiting) override;
private:
    int32 SpawnIndex = 0;
};
