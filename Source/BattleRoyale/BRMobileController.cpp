#include "BRMobileController.h"
#include "BRCharacter.h"
void ABRMobileController::MobileMove(FVector2D Axis)
{
 if (auto* C = Cast<ABRCharacter>(GetPawn())) {
 Axis = Axis.GetClampedToMaxSize(1.f);
 C->MoveForward(Axis.Y); C->MoveRight(Axis.X);
 }
}
void ABRMobileController::MobileLook(FVector2D Delta)
{
 if (IsLocalController()) { AddYawInput(Delta.X); AddPitchInput(Delta.Y); }
}
void ABRMobileController::MobileJump(bool bPressed)
{
 if (auto* C = Cast<ABRCharacter>(GetPawn())) { if (bPressed) C->Jump(); else C->StopJumping(); }
}
void ABRMobileController::MobileSprint(bool bPressed)
{
 if (auto* C = Cast<ABRCharacter>(GetPawn())) { if (bPressed) C->StartSprint(); else C->StopSprint(); }
}
void ABRMobileController::MobileCrouch()
{
 if (auto* C = Cast<ABRCharacter>(GetPawn())) C->ToggleCrouch();
}