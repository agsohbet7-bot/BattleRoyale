#pragma once
#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SaveGame.h"
#include "BRMobileController.generated.h"

UCLASS()
class BATTLEROYALE_API UBRProfile : public USaveGame
{
    GENERATED_BODY()
public:
    UPROPERTY(SaveGame) uint8 Look=2;
    UPROPERTY(SaveGame) bool bGyro=false;
    UPROPERTY(SaveGame) TArray<FString> Friends;
};

enum class EBRKey : uint8
{
    None, Walk, Look, Shoot, Aim, Reload, Switch, Jump, Crouch, Prone,
    Sprint, Use, Heal, Drink, LeanL, LeanR, Gyro, Start, Body, Suit, List, Host, Join
};
struct FBRButton
{
    EBRKey Key;
    FVector2D Position;
    float Radius;
    const TCHAR* Label;
};
struct FBRFinger
{
    EBRKey Key=EBRKey::None;
    FVector2D Origin=FVector2D::ZeroVector;
    FVector2D Last=FVector2D::ZeroVector;
};
struct FBRSoundCue
{
    float Angle=0;
    float End=0;
    bool bShot=false;
};

UCLASS()
class BATTLEROYALE_API ABRMobileController : public APlayerController
{
    GENERATED_BODY()
public:
    virtual void BeginPlay() override;
    virtual void PlayerTick(float DeltaSeconds) override;
    UFUNCTION(BlueprintCallable) void MobileMove(FVector2D Axis);
    UFUNCTION(BlueprintCallable) void MobileLook(FVector2D Delta);
    UFUNCTION(BlueprintCallable) void MobileJump(bool bPressed);
    UFUNCTION(BlueprintCallable) void MobileSprint(bool bPressed);
    UFUNCTION(BlueprintCallable) void MobileCrouch();
    UFUNCTION(Server,Reliable) void ServerReady();
    UFUNCTION(Client,Unreliable) void ClientCue(float Bearing,bool bShot);

    void Buttons(TArray<FBRButton>& Out) const;
    float Width=0, Height=0, Unit=1;
    FVector2D Stick=FVector2D::ZeroVector;
    TArray<FBRSoundCue> Sounds;
    UPROPERTY() TObjectPtr<UBRProfile> Profile;
    bool bRoster=false;
    FString Search;
    UFUNCTION(Exec) void FindPlayer(const FString& Query);
    UFUNCTION(Exec) void FriendID(int32 ID);
    UFUNCTION(Exec) void JoinMatch(const FString& Address);
    UFUNCTION(Exec) void HostMatch();
private:
    void Press(EBRKey Key,bool bDown);
    void SaveProfile();
    void OpenInput(bool bJoin);
    FBRFinger Fingers[10];
    TWeakObjectPtr<class ABRCharacter> LastAvatar;
    bool bInputOpen=false;
    TWeakPtr<class SWidget> InputPanel;
};
