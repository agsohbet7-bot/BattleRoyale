#pragma once
#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "BRHUD.generated.h"

UCLASS()
class BATTLEROYALE_API ABRHUD : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
private:
    void TextAt(const FString& Label,FVector2D Point,float Size,FLinearColor Color);
    void Ring(FVector2D Center,float Radius,FLinearColor Color,float Width);
};
