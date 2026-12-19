#pragma once
#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/HUD.h"
#include "KHSim.h"
#include "BRMobileController.generated.h"

class ABRField;
class ACameraActor;

UCLASS()
class BATTLEROYALE_API ABRHUD : public AHUD
{
    GENERATED_BODY()
  public:
    virtual void DrawHUD() override;
};

struct FKHZone
{
    int32 Key;
    FVector2D Origin, Size;
    bool Inside(FVector2D At) const
    {
        return At.X >= Origin.X && At.Y >= Origin.Y && At.X <= Origin.X + Size.X && At.Y <= Origin.Y + Size.Y;
    }
};
struct FKHFinger
{
    int32 Key = 0;
    FVector2D Start = FVector2D::ZeroVector, At = FVector2D::ZeroVector;
};
UCLASS()
class BATTLEROYALE_API ABRMobileController : public APlayerController
{
    GENERATED_BODY()
    friend class ABRHUD;
    friend class ABRGameMode;
    UPROPERTY(Transient)
    TObjectPtr<ABRField> Field;
    UPROPERTY(Transient)
    TObjectPtr<ACameraActor> ViewCam;
    TUniquePtr<kh::Game> Local;
    int32 LobbyGroup = 0, LobbySuit = 0, Visitors = 0;
    UFUNCTION(Server, Reliable)
    void ServerLobby(int32 Squad, int32 Suit);
    UFUNCTION(Client, Reliable)
    void ClientLineup(int32 Packed);
    int32 Slot = -1, Region = 0, Style = 0, Group = 0, Panel = 0, MapSide = 1, TeamSide = 0;
    bool LastFire = false, Ads = false, UseGyro = false, SoundOn = true, FirstPerson = false, PendingJoin = false;
    double YawRad = 0, PitchRad = 0, Cooldown = 0;
    float Sensitivity = 1, GyroScale = 1;
    kh::Mode Previous = kh::Mode::Out;
    TArray<FKHZone> Zones;
    FKHFinger Fingers[11];
    FVector2D Stick = FVector2D::ZeroVector;
    FString Status, HostIP;
    kh::Game *State() const;
    void Tap(int32 Id, FVector2D At);
    void SampleInput(float Seconds);
    void LocalAction(kh::Operation Op, int32 Param = -1, kh::V Point = {});
    void DrawUI(ABRHUD *Screen, float W, float H);
    void BroadcastFrame(kh::Game &Game);
    UFUNCTION(Server, Reliable)
    void ServerJoin(int32 MapIndex, int32 Suit, int32 Squad);
    UFUNCTION(Server, Reliable)
    void ServerReturn();
    UFUNCTION(Server, Unreliable)
    void ServerControls(float Forward, float Strafe, float Heading, float Elevation, uint8 Flags);
    UFUNCTION(Server, Reliable)
    void ServerDo(uint8 Op, int32 Param, float X, float Y);
    UFUNCTION(Client, Reliable)
    void ClientReady(int32 Id, int32 MapIndex, int32 Result);
    UFUNCTION(Client, Unreliable)
    void ClientFrame(const TArray<uint8> &Bytes);

  public:
    ABRMobileController();
    virtual void BeginPlay() override;
    virtual void PlayerTick(float DeltaSeconds) override;
};
