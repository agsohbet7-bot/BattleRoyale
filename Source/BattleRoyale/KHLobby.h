#pragma once
#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "KHLobby.generated.h"

USTRUCT()
struct FKHDirectoryRow
{
    GENERATED_BODY()
    UPROPERTY()
    int32 Number = 0;
    UPROPERTY()
    FString Alias;
    UPROPERTY()
    int32 Squad = 0;
    UPROPERTY()
    int32 Outfit = 0;
    UPROPERTY()
    int32 Availability = 0;
    UPROPERTY()
    bool Linked = false;
    UPROPERTY()
    bool Incoming = false;
    UPROPERTY()
    bool Sent = false;
    UPROPERTY()
    bool Invitation = false;
};
USTRUCT()
struct FKHProfile
{
    GENERATED_BODY()
    UPROPERTY(SaveGame)
    FGuid LocalKey;
    UPROPERTY(SaveGame)
    FString Alias;
    UPROPERTY(SaveGame)
    TArray<int32> Contacts;
    UPROPERTY(SaveGame)
    TArray<int32> Pending;
    UPROPERTY(SaveGame)
    int32 Availability = 0;
};
UCLASS()
class BATTLEROYALE_API UKHBook : public USaveGame
{
    GENERATED_BODY()
  public:
    UPROPERTY(SaveGame)
    FGuid Host;
    UPROPERTY(SaveGame)
    TMap<int32, FKHProfile> Profiles;
};
struct FKHChatLine
{
    int32 Peer;
    bool Incoming;
    FString Body;
};
