#include "BRHealthComponent.h"
#include "Net/UnrealNetwork.h"
#include "GameFramework/Actor.h"
UBRHealthComponent::UBRHealthComponent()
{
 SetIsReplicatedByDefault(true);
 PrimaryComponentTick.bCanEverTick = false;
}
void UBRHealthComponent::BeginPlay()
{
 Super::BeginPlay();
 if (GetOwner()->HasAuthority()) Health = FMath::Max(1.f, MaxHealth);
}
void UBRHealthComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
 Super::GetLifetimeReplicatedProps(OutLifetimeProps);
 DOREPLIFETIME_CONDITION(UBRHealthComponent, Health, COND_OwnerOnly);
}
void UBRHealthComponent::ApplyHealthDelta(float Delta)
{
 if (!GetOwner()->HasAuthority() || !FMath::IsFinite(Delta) || Health <= 0.f) return;
 Health = FMath::Clamp(Health + Delta, 0.f, FMath::Max(1.f, MaxHealth));
 OnRep_Health();
}
void UBRHealthComponent::OnRep_Health() { OnHealthChanged.Broadcast(Health); }
void UBRHealthComponent::ResetHealth()
{
    if (!GetOwner()->HasAuthority()) return;
    Health = FMath::Max(1.f, MaxHealth);
    OnRep_Health();
}
