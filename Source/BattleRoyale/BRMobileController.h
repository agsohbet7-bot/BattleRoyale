#pragma once
#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "BRMobileController.generated.h"

UCLASS()
class BATTLEROYALE_API ABRMobileController : public APlayerController
{
 GENERATED_BODY()
public:
 UFUNCTION(BlueprintCallable) void MobileMove(FVector2D Axis);
 UFUNCTION(BlueprintCallable) void MobileLook(FVector2D Delta);
 UFUNCTION(BlueprintCallable) void MobileJump(bool bPressed);
 UFUNCTION(BlueprintCallable) void MobileSprint(bool bPressed);
 UFUNCTION(BlueprintCallable) void MobileCrouch();
};