#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "BRHealthComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FBRHealthChanged, float, Health);
UCLASS(ClassGroup=(BattleRoyale), meta=(BlueprintSpawnableComponent))
class BATTLEROYALE_API UBRHealthComponent : public UActorComponent
{
 GENERATED_BODY()
public:
 UBRHealthComponent();
 void ResetHealth();
 UPROPERTY(EditDefaultsOnly, BlueprintReadOnly) float MaxHealth = 100.f;
 UPROPERTY(ReplicatedUsing=OnRep_Health, BlueprintReadOnly) float Health = 100.f;
 UPROPERTY(BlueprintAssignable) FBRHealthChanged OnHealthChanged;
 UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly) void ApplyHealthDelta(float Delta);
 virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
protected:
 virtual void BeginPlay() override;
 UFUNCTION() void OnRep_Health();
};