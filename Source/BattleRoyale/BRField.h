#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ProceduralMeshComponent.h"
#include "KHSim.h"
#include "BRField.generated.h"
class UMaterialInterface;
class ACameraActor;

struct FKHModel
{
    TArray<FVector> P, N;
    TArray<int32> Faces;
    TArray<FVector2D> UV;
    TArray<FColor> Tint;
    TArray<FProcMeshTangent> Tangents;
    void Add(FVector V, FVector Normal, FColor RGB);
};
struct FKHInstance
{
    UProceduralMeshComponent *Part = nullptr;
    FString Type;
    int32 Stamp = 0;
};
UCLASS()
class BATTLEROYALE_API ABRField : public AActor
{
    GENERATED_BODY()
    UPROPERTY(Transient)
    TObjectPtr<UMaterialInterface> Surface;
    TMap<FString, FKHModel> Models;
    TMap<int32, FKHInstance> Items;
    TArray<UProceduralMeshComponent *> Tiles;
    TArray<int32> Detail;
    int32 CurrentMap = -1, Frame = 0;
    double RecentShot = -100, RecentStep = -100;
    UProceduralMeshComponent *NewSection();
    void Upload(UProceduralMeshComponent *Section, const FKHModel &Data);
    void Put(int32 Key, const FString &Name, FVector Point, FQuat Rotation = FQuat::Identity,
             FVector Size = FVector::OneVector);
    void Human(int32 Key, const kh::Player &Person, double GameTime, bool Preview = false);
    void Landscape(const kh::Region &Region, kh::V Origin);
    void Populate(const kh::Game &WorldData, kh::V Origin, double Altitude);
    void InitKit();
    void Conclude();
    void Audio(bool Gun, double Strength);

  public:
    ABRField();
    bool ValidKit = false;
    virtual void BeginPlay() override;
    void Lobby(ACameraActor *Eye, int32 Suit, int32 Guests);
    void Display(ACameraActor *Eye, const kh::Game &State, int32 Id, double Yaw, double Pitch, bool Ads,
                 bool FirstPerson, bool Sound);
};
