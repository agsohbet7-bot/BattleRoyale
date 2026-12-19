#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "BRCharacter.generated.h"

class USpringArmComponent;
class UCameraComponent;
class UBRHealthComponent;
class ABRFieldItem;
class ABRMatchState;
class UStaticMeshComponent;
class USoundWave;

UCLASS()
class BATTLEROYALE_API ABRCharacter : public ACharacter
{
    GENERATED_BODY()
public:
    ABRCharacter();
    virtual void SetupPlayerInputComponent(UInputComponent* Input) override;
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
    virtual float TakeDamage(float DamageAmount, FDamageEvent const& Event, AController* EventInstigator, AActor* DamageCauser) override;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly) TObjectPtr<UBRHealthComponent> HealthComponent;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly) TObjectPtr<USpringArmComponent> CameraBoom;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly) TObjectPtr<UCameraComponent> FollowCamera;
    UPROPERTY(ReplicatedUsing=RefreshLook) uint8 Look = 2;
    UPROPERTY(ReplicatedUsing=RefreshLook) uint8 Slot = 0;
    UPROPERTY(Replicated) TArray<int32> Rounds;
    UPROPERTY(Replicated) int32 Reserve = 120;
    UPROPERTY(Replicated) int32 Kits = 1;
    UPROPERTY(Replicated) int32 Drinks = 1;
    UPROPERTY(Replicated) int32 Kills = 0;
    UPROPERTY(Replicated) float ReloadEnd = 0;
    UPROPERTY(Replicated) float BoostEnd = 0;
    UPROPERTY(ReplicatedUsing=OnRep_Ride) TObjectPtr<ABRFieldItem> Ride;
    UPROPERTY(ReplicatedUsing=UpdateMotion) bool bDropped = false;
    UPROPERTY(ReplicatedUsing=UpdateMotion) bool bOut = false;
    UPROPERTY(ReplicatedUsing=UpdateMotion) bool bFlat = false;
    UPROPERTY(ReplicatedUsing=UpdateMotion) bool bRunning = false;
    UPROPERTY(Replicated) int8 Lean = 0;
    UPROPERTY(Replicated) bool bComputer = false;

    UFUNCTION(BlueprintCallable) void MoveForward(float Value);
    UFUNCTION(BlueprintCallable) void MoveRight(float Value);
    UFUNCTION(BlueprintCallable) void ToggleCrouch();
    UFUNCTION(BlueprintCallable) void StartSprint();
    UFUNCTION(BlueprintCallable) void StopSprint();

    UFUNCTION(Server,Reliable) void ServerLook(uint8 NewLook);
    UFUNCTION(Server,Reliable) void ServerSprint(bool bOn);
    UFUNCTION(Server,Reliable) void ServerLean(int32 Direction);
    UFUNCTION(Server,Reliable) void ServerProne();
    UFUNCTION(Server,Reliable) void ServerSwitch();
    UFUNCTION(Server,Reliable) void ServerReload();
    UFUNCTION(Server,Reliable) void ServerUse(int32 Kind);
    UFUNCTION(Server,Unreliable) void ServerShot();
    UFUNCTION(Server,Unreliable) void ServerDrive(float Forward, float Right);
    UFUNCTION(Client,Unreliable) void ClientHit(bool bDowned);

    void FireStart();
    void FireStop();
    void ToggleAim();
    void DoJump();
    void SetRide(ABRFieldItem* Vehicle);
    void DropAt(const FVector& Position);
    void ResetRound(const FVector& Position);
    void Think();
    bool InMatch() const;
    bool CanAct() const;
    int32 Ammo() const;
    float Clock() const;
    bool bADS = false;
    float HitUntil = 0;
    float KickUntil = 0;
    bool bLastDowned = false;

private:
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Pieces;
    UPROPERTY() TArray<TObjectPtr<USoundWave>> FX;
    void PlayFX(int32 Index);
    int32 InventoryTotal=-1;
    bool bReloadSound=false;
    UPROPERTY(ReplicatedUsing=ShotFX) uint8 ShotSerial = 0;
    UFUNCTION() void RefreshLook();
    UFUNCTION() void UpdateMotion();
    UFUNCTION() void OnRep_Ride();
    UFUNCTION() void ShotFX();
    UFUNCTION() void HealthChanged(float Amount);
    void FireOnce(const FVector& Direction);
    void Animate(float DeltaSeconds);
    void LocalShot();
    float NextShot=0, NextInput=0, Stride=0, NextFootstep=0, NextDecision=0;
    float DriveForward=0, DriveRight=0, NextDrive=0;
    bool bHeld=false;
    FVector DesiredMove=FVector::ZeroVector;
};
