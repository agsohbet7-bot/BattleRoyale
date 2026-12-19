#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "BRCharacter.generated.h"

class USpringArmComponent;
class UCameraComponent;
class UBRHealthComponent;

UCLASS()
class BATTLEROYALE_API ABRCharacter : public ACharacter
{
 GENERATED_BODY()
public:
 ABRCharacter();
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly) TObjectPtr<UBRHealthComponent> HealthComponent;
 virtual void SetupPlayerInputComponent(UInputComponent* Input) override;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly) TObjectPtr<USpringArmComponent> CameraBoom;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly) TObjectPtr<UCameraComponent> FollowCamera;
 UFUNCTION(BlueprintCallable) void MoveForward(float Value);
 UFUNCTION(BlueprintCallable) void MoveRight(float Value);
 UFUNCTION(BlueprintCallable) void ToggleCrouch();
 UFUNCTION(BlueprintCallable) void StartSprint();
 UFUNCTION(BlueprintCallable) void StopSprint();
protected:
 UFUNCTION(Server, Reliable) void ServerSetSprint(bool bSprint);
 void ApplySprint(bool bSprint);
};