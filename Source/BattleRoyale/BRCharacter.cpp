#include "BRCharacter.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/InputComponent.h"
ABRCharacter::ABRCharacter()
{
 bReplicates = true;
 bUseControllerRotationYaw = false;
 GetCharacterMovement()->bOrientRotationToMovement = true;
 GetCharacterMovement()->GetNavAgentPropertiesRef().bCanCrouch = true;
 GetCharacterMovement()->MaxWalkSpeed = 450.f;
 GetCharacterMovement()->MaxWalkSpeedCrouched = 220.f;
 GetCharacterMovement()->JumpZVelocity = 520.f;
 GetCharacterMovement()->AirControl = 0.25f;
 CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
 CameraBoom->SetupAttachment(RootComponent);
 CameraBoom->TargetArmLength = 320.f;
 CameraBoom->bUsePawnControlRotation = true;
 FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
 FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
}
void ABRCharacter::SetupPlayerInputComponent(UInputComponent* Input)
{
 Super::SetupPlayerInputComponent(Input);
 Input->BindAxis("MoveForward", this, &ABRCharacter::MoveForward);
 Input->BindAxis("MoveRight", this, &ABRCharacter::MoveRight);
 Input->BindAxis("Turn", this, &APawn::AddControllerYawInput);
 Input->BindAxis("LookUp", this, &APawn::AddControllerPitchInput);
 Input->BindAction("Jump", IE_Pressed, this, &ACharacter::Jump);
 Input->BindAction("Jump", IE_Released, this, &ACharacter::StopJumping);
 Input->BindAction("Crouch", IE_Pressed, this, &ABRCharacter::ToggleCrouch);
 Input->BindAction("Sprint", IE_Pressed, this, &ABRCharacter::StartSprint);
 Input->BindAction("Sprint", IE_Released, this, &ABRCharacter::StopSprint);
}
void ABRCharacter::MoveForward(float Value)
{
 if (Controller) AddMovementInput(FRotationMatrix(FRotator(0, Controller->GetControlRotation().Yaw, 0)).GetUnitAxis(EAxis::X), Value);
}
void ABRCharacter::MoveRight(float Value)
{
 if (Controller) AddMovementInput(FRotationMatrix(FRotator(0, Controller->GetControlRotation().Yaw, 0)).GetUnitAxis(EAxis::Y), Value);
}
void ABRCharacter::ToggleCrouch() { if (bIsCrouched) UnCrouch(); else Crouch(); }
void ABRCharacter::ApplySprint(bool bSprint) { GetCharacterMovement()->MaxWalkSpeed = bSprint ? 650.f : 450.f; }
void ABRCharacter::ServerSetSprint_Implementation(bool bSprint) { ApplySprint(bSprint); }
void ABRCharacter::StartSprint() { ApplySprint(true); if (!HasAuthority()) ServerSetSprint(true); }
void ABRCharacter::StopSprint() { ApplySprint(false); if (!HasAuthority()) ServerSetSprint(false); }
