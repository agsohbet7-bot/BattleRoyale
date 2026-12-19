#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BRFieldItem.generated.h"

class UHierarchicalInstancedStaticMeshComponent;
class UBoxComponent;
class ABRCharacter;

UCLASS()
class BATTLEROYALE_API ABRCluster : public AActor
{
    GENERATED_BODY()
public:
    ABRCluster();
    UPROPERTY(VisibleAnywhere) TObjectPtr<UHierarchicalInstancedStaticMeshComponent> Instances;
};

UCLASS()
class BATTLEROYALE_API ABRFieldItem : public AActor
{
    GENERATED_BODY()
public:
    ABRFieldItem();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
    UPROPERTY(EditAnywhere, Category="Field") int32 Kind = 0;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UBoxComponent> Hull;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Model;
    UPROPERTY(Replicated) TObjectPtr<ABRCharacter> Driver;
    UPROPERTY(ReplicatedUsing=OnRep_Taken) bool bTaken = false;
    void Consume();
    bool Board(ABRCharacter* Character);
    bool Leave(bool bForce = false);
    void ResetItem();
    void Control(float Forward, float Right);
private:
    UFUNCTION() void OnRep_Taken();
    FTransform Initial;
    float Drive = 0, Steering = 0, Speed = 0, LastControl = 0;
};
