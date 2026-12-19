#include "BRCharacter.h"
#include "BRFieldItem.h"
#include "BRGameMode.h"
#include "BRHealthComponent.h"
#include "BRMatchState.h"
#include "BRRules.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/InputComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"
#include "Sound/SoundWave.h"

ABRCharacter::ABRCharacter()
{
    bReplicates=true;
    PrimaryActorTick.bCanEverTick=true;
    HealthComponent=CreateDefaultSubobject<UBRHealthComponent>(TEXT("HealthComponent"));
    GetCapsuleComponent()->InitCapsuleSize(39,95);
    GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
    auto* Move=GetCharacterMovement();
    Move->bOrientRotationToMovement=false;
    Move->bRunPhysicsWithNoController=true;
    Move->GetNavAgentPropertiesRef().bCanCrouch=true;
    Move->MaxWalkSpeed=450;
    Move->MaxWalkSpeedCrouched=220;
    Move->JumpZVelocity=520;
    Move->AirControl=.25f;
    bUseControllerRotationYaw=true;
    CameraBoom=CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
    CameraBoom->SetupAttachment(GetRootComponent());
    CameraBoom->TargetArmLength=310;
    CameraBoom->TargetOffset=FVector(0,0,56);
    CameraBoom->SocketOffset=FVector(0,61,0);
    CameraBoom->bUsePawnControlRotation=true;
    FollowCamera=CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
    FollowCamera->SetupAttachment(CameraBoom,USpringArmComponent::SocketName);
    for (int32 Index=0; Index<7; ++Index)
    {
        const FName Part(*FString::Printf(TEXT("FieldPart%d"),Index));
        auto* Piece=CreateDefaultSubobject<UStaticMeshComponent>(Part);
        Piece->SetupAttachment(GetRootComponent());
        Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Piece->SetCanEverAffectNavigation(false);
        Pieces.Add(Piece);
    }
}

void ABRCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(ABRCharacter,Look);
    DOREPLIFETIME(ABRCharacter,Slot);
    DOREPLIFETIME(ABRCharacter,Ride);
    DOREPLIFETIME(ABRCharacter,bDropped);
    DOREPLIFETIME(ABRCharacter,bOut);
    DOREPLIFETIME(ABRCharacter,bRunning);
    DOREPLIFETIME(ABRCharacter,bFlat);
    DOREPLIFETIME(ABRCharacter,Lean);
    DOREPLIFETIME(ABRCharacter,ShotSerial);
    DOREPLIFETIME(ABRCharacter,bComputer);
    DOREPLIFETIME_CONDITION(ABRCharacter,Rounds,COND_OwnerOnly);
    DOREPLIFETIME_CONDITION(ABRCharacter,Reserve,COND_OwnerOnly);
    DOREPLIFETIME_CONDITION(ABRCharacter,Kits,COND_OwnerOnly);
    DOREPLIFETIME_CONDITION(ABRCharacter,Drinks,COND_OwnerOnly);
    DOREPLIFETIME_CONDITION(ABRCharacter,Kills,COND_OwnerOnly);
    DOREPLIFETIME_CONDITION(ABRCharacter,ReloadEnd,COND_OwnerOnly);
    DOREPLIFETIME_CONDITION(ABRCharacter,BoostEnd,COND_OwnerOnly);
}

void ABRCharacter::BeginPlay()
{
    Super::BeginPlay();
    HealthComponent->OnHealthChanged.AddDynamic(this,&ABRCharacter::HealthChanged);
    if (HasAuthority()) for (const auto& Gun:Northshore::Arsenal) Rounds.Add(Gun.Magazine);
    if (GetNetMode()!=NM_DedicatedServer)
    {
        for (const TCHAR* Name : {TEXT("Shot0"),TEXT("Shot1"),TEXT("Shot2"),TEXT("Shot3"),TEXT("Shot4"),TEXT("Shot5"),
                                  TEXT("Step"),TEXT("Reload"),TEXT("Pickup")})
        {
            const FString Path=FString::Printf(TEXT("/Game/Northshore/Parts/%s.%s"),Name,Name);
            FX.Add(LoadObject<USoundWave>(nullptr,*Path));
        }
    }
    RefreshLook();
    UpdateMotion();
}
void ABRCharacter::RefreshLook()
{
    if (GetNetMode()==NM_DedicatedServer || Pieces.Num()!=7) return;
    static const TCHAR* Suits[]={TEXT("Urban"),TEXT("Forest"),TEXT("Desert"),TEXT("Winter")};
    static const TCHAR* Parts[]={TEXT("Body"),TEXT("ThighL"),TEXT("ShinL"),TEXT("ThighR"),TEXT("ShinR")};
    const FString Base=FString::Printf(TEXT("%s_%s_"),Look%2 ? TEXT("F"):TEXT("M"),Suits[(Look/2)%4]);
    for (int32 Index=0; Index<7; ++Index)
    {
        FString Name=Base;
        if (Index<5) Name+=Parts[Index];
        else if (Index==5) Name=UTF8_TO_TCHAR(Northshore::Arsenal[Slot].Asset);
        else Name=TEXT("Chute");
        const FString Path=FString::Printf(TEXT("/Game/Northshore/Parts/%s.%s"),*Name,*Name);
        Pieces[Index]->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,*Path));
    }
    UpdateMotion();
}
void ABRCharacter::UpdateMotion()
{
    auto* Move=GetCharacterMovement();
    Move->MaxWalkSpeed=bFlat ? 103 : bRunning ? 680 : 450;
    Move->MaxWalkSpeedCrouched=bFlat ? 103 : 220;
    Move->GravityScale=bDropped ? .17f : 1.f;
    Move->AirControl=bDropped ? .96f : .25f;
    SetActorEnableCollision(!bOut && !Ride);
    if (bOut || Ride)
    {
        Move->DisableMovement();
        FireStop();
        bADS=false;
    }
    else if (Move->MovementMode==MOVE_None) Move->SetMovementMode(MOVE_Falling);
    for (int32 Index=0; Index<Pieces.Num(); ++Index)
        Pieces[Index]->SetVisibility(!bOut && !Ride && (Index==6 ? bDropped : Index!=5 || !bDropped));
}
void ABRCharacter::Animate(float Dt)
{
    if (IsLocallyControlled())
    {
        const auto* Match=GetWorld()->GetGameState<ABRMatchState>();
        const bool Lobby=Match && Match->Phase==EBRPhase::Lobby;
        const float Zoom=bADS && !Ride ? Northshore::Arsenal[Slot].Zoom : 87.f;
        FollowCamera->SetFieldOfView(FMath::FInterpTo(FollowCamera->FieldOfView,Zoom,Dt,14));
        CameraBoom->TargetArmLength=FMath::FInterpTo(CameraBoom->TargetArmLength,Ride?714.f:bADS?146.f:312.f,Dt,9);
        CameraBoom->SocketOffset.Y=Lobby||Ride?0:(bADS?35:58)+Lean*24;
        CameraBoom->bUsePawnControlRotation=!Lobby;
        if (Lobby) CameraBoom->SetRelativeRotation(FRotator(-7,161,0));
        CameraBoom->TargetOffset.Z=Lobby ? 14:Ride?220:bFlat ? 17:56;
    }
    if (Ride || bOut || GetNetMode()==NM_DedicatedServer) return;
    const float Speed=GetVelocity().Size2D();
    Stride+=Dt*Speed*.033f;
    const float Swing=GetCharacterMovement()->IsFalling()?0.f:FMath::Min(1.f,Speed/240.f);
    const float Bend=bIsCrouched ? 1.f:0.f;
    const float Z=GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    const FVector Foot(0,0,-Z);
    const FVector Hip(0,0,89.9);
    const float Bob=Swing*FMath::Abs(FMath::Sin(Stride))*2.8f;
    FVector BodyAt=Foot+Hip+FVector(0,0,Bob-39*Bend);
    const float Pitch=FRotator::NormalizeAxis(GetBaseAimRotation().Pitch);
    FRotator Rotation(FMath::Clamp(Pitch,-42.f,48.f)*.58f-7*Bend,0,Lean*16.f);
    if (bFlat) { Rotation.Pitch=-70; BodyAt.Z=Foot.Z+26; }
    const FQuat Torso=Rotation.Quaternion();
    Pieces[0]->SetRelativeLocationAndRotation(BodyAt-Torso.RotateVector(Hip),Torso);
    for (int32 Side=0; Side<2; ++Side)
    {
        const float Sign=Side ? 1.f:-1.f;
        const float Cycle=Sign*FMath::Sin(Stride)*Swing;
        const float Thigh=bFlat ? -83.f : (Cycle*33+54*Bend+(bDropped?22:0));
        const float Shin=bFlat ? -94.f : Thigh-111*Bend-41*FMath::Max(0.f,Sign*FMath::Cos(Stride))*Swing-(bDropped?45:0);
        const FRotator A(Thigh,0,0), B(Shin,0,0);
        const FVector Knee(2,0,49.1);
        const FVector Pivot=BodyAt-A.RotateVector(Hip);
        Pieces[1+2*Side]->SetRelativeLocationAndRotation(Pivot,A);
        Pieces[2+2*Side]->SetRelativeLocationAndRotation(Pivot+A.RotateVector(Knee)-B.RotateVector(Knee),B);
    }
    const float Kick=FMath::Clamp((KickUntil-Clock())*15.f,0.f,1.f);
    const FVector GunAt=bFlat ? BodyAt+FVector(74-4*Kick,12,7) :
        BodyAt+Torso.RotateVector(FVector(24.4-4*Kick,9,43.6));
    const FQuat GunRotation=bFlat ? FRotator(Pitch,0,0).Quaternion() : Torso;
    Pieces[5]->SetRelativeLocationAndRotation(GunAt,GunRotation*FRotator(Kick*4,0,0).Quaternion());
    Pieces[6]->SetRelativeLocation(Foot);
}
float ABRCharacter::Clock() const
{
    const auto* State=GetWorld()->GetGameState<ABRMatchState>();
    return State ? State->GetServerWorldTimeSeconds() : GetWorld()->GetTimeSeconds();
}
bool ABRCharacter::InMatch() const
{
    const auto* State=GetWorld()->GetGameState<ABRMatchState>();
    return State && State->Phase==EBRPhase::Playing && !bOut;
}
bool ABRCharacter::CanAct() const { return InMatch() && !Ride && !bDropped; }
int32 ABRCharacter::Ammo() const { return Rounds.IsValidIndex(Slot) ? Rounds[Slot] : 0; }

void ABRCharacter::SetupPlayerInputComponent(UInputComponent* Input)
{
    Super::SetupPlayerInputComponent(Input);
    Input->BindAxis("MoveForward",this,&ABRCharacter::MoveForward);
    Input->BindAxis("MoveRight",this,&ABRCharacter::MoveRight);
    Input->BindAxis("Turn",this,&APawn::AddControllerYawInput);
    Input->BindAxis("LookUp",this,&APawn::AddControllerPitchInput);
    Input->BindAction("Jump",IE_Pressed,this,&ABRCharacter::DoJump);
    Input->BindAction("Jump",IE_Released,this,&ACharacter::StopJumping);
    Input->BindAction("Crouch",IE_Pressed,this,&ABRCharacter::ToggleCrouch);
    Input->BindAction("Sprint",IE_Pressed,this,&ABRCharacter::StartSprint);
    Input->BindAction("Sprint",IE_Released,this,&ABRCharacter::StopSprint);
    Input->BindAction("Fire",IE_Pressed,this,&ABRCharacter::FireStart);
    Input->BindAction("Fire",IE_Released,this,&ABRCharacter::FireStop);
    Input->BindAction("Aim",IE_Pressed,this,&ABRCharacter::ToggleAim);
    Input->BindAction("NextWeapon",IE_Pressed,this,&ABRCharacter::ServerSwitch);
    Input->BindAction("Reload",IE_Pressed,this,&ABRCharacter::ServerReload);
    Input->BindAction("Prone",IE_Pressed,this,&ABRCharacter::ServerProne);
}
void ABRCharacter::MoveForward(float Value)
{
    if (!Controller || !InMatch()) return;
    if (Ride) { DriveForward+=Value; return; }
    AddMovementInput(FRotator(0,Controller->GetControlRotation().Yaw,0).Vector(),Value);
}
void ABRCharacter::MoveRight(float Value)
{
    if (!Controller || !InMatch()) return;
    if (Ride) { DriveRight+=Value; return; }
    AddMovementInput(FRotator(0,Controller->GetControlRotation().Yaw+90,0).Vector(),Value);
}
void ABRCharacter::ServerLook_Implementation(uint8 NewLook)
{
    auto* State=GetWorld()->GetGameState<ABRMatchState>();
    if (State && State->Phase==EBRPhase::Lobby && NewLook<8) { Look=NewLook; RefreshLook(); }
}
void ABRCharacter::DoJump() { if (CanAct() && !bFlat) Jump(); }
void ABRCharacter::ToggleCrouch()
{
    if (!CanAct()) return;
    if (bFlat) { ServerProne(); UnCrouch(); }
    else if (bIsCrouched) UnCrouch();
    else Crouch();
}
void ABRCharacter::ServerProne_Implementation()
{
    if (!CanAct() || GetCharacterMovement()->IsFalling()) return;
    bFlat=!bFlat;
    bRunning=false;
    if (bFlat) Crouch(); else UnCrouch();
    UpdateMotion();
}
void ABRCharacter::ServerLean_Implementation(int32 Value)
{
    if (CanAct()) Lean=(Lean==Value ? 0 : FMath::Clamp(Value,-1,1));
}
void ABRCharacter::StartSprint()
{
    if (CanAct() && !bFlat) { bRunning=true; UpdateMotion(); ServerSprint(true); }
}
void ABRCharacter::StopSprint() { bRunning=false; UpdateMotion(); ServerSprint(false); }
void ABRCharacter::ServerSprint_Implementation(bool bOn)
{
    bRunning=bOn && CanAct() && !bFlat;
    UpdateMotion();
}
void ABRCharacter::SetRide(ABRFieldItem* Vehicle)
{
    Ride=Vehicle;
    bRunning=false;
    Lean=0;
    ReloadEnd=0;
    OnRep_Ride();
    ForceNetUpdate();
}
void ABRCharacter::OnRep_Ride()
{
    bUseControllerRotationYaw=!Ride;
    DriveForward=DriveRight=0;
    UpdateMotion();
}
void ABRCharacter::ServerDrive_Implementation(float F,float R)
{
    if (InMatch() && Ride && Ride->Driver==this && FMath::IsFinite(F) && FMath::IsFinite(R)) Ride->Control(F,R);
}
void ABRCharacter::ServerUse_Implementation(int32 Kind)
{
    if (!InMatch() || bDropped) return;
    if (Ride) { if (Kind==0) Ride->Leave(); return; }
    if (Kind==1 && Kits>0 && HealthComponent->Health<HealthComponent->MaxHealth)
    {
        --Kits;
        HealthComponent->ApplyHealthDelta(55);
    }
    if (Kind==2 && Drinks>0 && BoostEnd<=Clock()) { --Drinks; BoostEnd=Clock()+20; }
    if (Kind!=0 || bFlat) return;
    ABRFieldItem* Best=nullptr;
    double Distance=546;
    for (TActorIterator<ABRFieldItem> It(GetWorld());It;++It)
    {
        if (It->bTaken || It->Driver || (It->Kind==0 && Kits>=5) || (It->Kind==1 && Reserve>=300)
            || (It->Kind==2 && Drinks>=5)) continue;
        const double D=FVector::Dist(It->GetActorLocation(),GetActorLocation());
        if (D>=Distance || (It->Kind<3 && D>275)) continue;
        FHitResult Obstruction;
        FCollisionQueryParams Query(SCENE_QUERY_STAT(Pickup),false,this);
        Query.AddIgnoredActor(*It);
        if (GetWorld()->LineTraceSingleByChannel(Obstruction,GetActorLocation(),It->GetActorLocation()+FVector(0,0,22),ECC_Visibility,Query)
            && It->Kind!=6) continue;
        Best=*It;
        Distance=D;
    }
    if (!Best) return;
    if (Best->Kind>=3) { Best->Board(this); return; }
    if (Best->Kind==0) ++Kits;
    if (Best->Kind==1) Reserve=FMath::Min(300,Reserve+45);
    if (Best->Kind==2) ++Drinks;
    Best->Consume();
}

void ABRCharacter::ToggleAim() { if (CanAct()) bADS=!bADS; }
void ABRCharacter::FireStart() { bHeld=true; LocalShot(); }
void ABRCharacter::FireStop() { bHeld=false; }
void ABRCharacter::LocalShot()
{
    if (!Northshore::CanFire(Clock(),NextInput,ReloadEnd>0,Ammo(),CanAct())) return;
    NextInput=Clock()+Northshore::Arsenal[Slot].Interval;
    ServerShot();
}
void ABRCharacter::ServerSwitch_Implementation()
{
    if (!CanAct()) return;
    ReloadEnd=0;
    Slot=(Slot+1)%Northshore::WeaponCount;
    NextShot=FMath::Max(NextShot,Clock()+.21f);
    RefreshLook();
}
void ABRCharacter::ServerReload_Implementation()
{
    const auto& Gun=Northshore::Arsenal[Slot];
    if (CanAct() && ReloadEnd==0 && Northshore::Refill(Ammo(),Gun.Magazine,Reserve)>0)
        ReloadEnd=Clock()+Gun.Reload;
}
void ABRCharacter::ServerShot_Implementation()
{
    if (Controller && CanAct()) FireOnce(Controller->GetControlRotation().Vector());
}
void ABRCharacter::PlayFX(int32 Index)
{
    if (!FX.IsValidIndex(Index) || !FX[Index]) return;
    if (IsLocallyControlled() && !bComputer)
    {
        UGameplayStatics::PlaySound2D(this,FX[Index],.65f);
        return;
    }
    if (Index>6) return;
    auto* Listener=UGameplayStatics::GetPlayerPawn(this,0);
    if (!Listener) return;
    const float Distance=FVector::Dist(Listener->GetActorLocation(),GetActorLocation());
    if (!Northshore::CanHear(Index<6,Distance)) return;
    UGameplayStatics::PlaySoundAtLocation(this,FX[Index],GetActorLocation(),.8f/(1+Distance/900));
}
void ABRCharacter::ShotFX()
{
    KickUntil=Clock()+.067f;
    PlayFX(Slot);
}
void ABRCharacter::ClientHit_Implementation(bool bDowned)
{
    HitUntil=Clock()+.21f;
    bLastDowned=bDowned;
}
void ABRCharacter::FireOnce(const FVector& Direction)
{
    if (!HasAuthority() || !Northshore::CanFire(Clock(),NextShot,ReloadEnd>0,Ammo(),CanAct())) return;
    const auto& Gun=Northshore::Arsenal[Slot];
    NextShot=Clock()+Gun.Interval;
    --Rounds[Slot];
    ++ShotSerial;
    ShotFX();
    if (auto* GM=GetWorld()->GetAuthGameMode<ABRGameMode>()) GM->EmitNoise(this,true);
    const FVector Eyes=GetActorLocation()+FVector(0,0,bFlat ? -14:bIsCrouched?32:55);
    const FVector Offset=GetActorRightVector()*(Lean*24+10);
    FCollisionQueryParams Query(SCENE_QUERY_STAT(FieldShot),false,this);
    FVector Muzzle=Eyes;
    if (!GetWorld()->LineTraceTestByChannel(Eyes,Eyes+Offset,ECC_Visibility,Query)) Muzzle+=Offset;
    // A shoulder view can see past cover. Always trace from the player to the focus point as well.
    FVector Aim=Direction;
    if (!bComputer)
    {
        const FVector View=Eyes+GetActorRightVector()*(Lean*24+50);
        FHitResult Focus;
        const bool bFocus=GetWorld()->LineTraceSingleByChannel(Focus,View,View+Direction*Gun.Range,ECC_Visibility,Query);
        if (bFocus) Aim=(Focus.ImpactPoint-Muzzle).GetSafeNormal();
    }
    for (int32 I=0; I<Gun.Pellets; ++I)
    {
        FVector Ray=Gun.Pellets>1 ? FMath::VRandCone(Aim,.061f) : Aim;
        FHitResult Hit;
        if (!GetWorld()->LineTraceSingleByChannel(Hit,Muzzle,Muzzle+Ray*Gun.Range,ECC_Visibility,Query)) continue;
        auto* Target=Cast<ABRCharacter>(Hit.GetActor());
        if (auto* Vehicle=Cast<ABRFieldItem>(Hit.GetActor())) Target=Vehicle->Driver;
        if (!Target || Target==this || Target->bOut) continue;
        UGameplayStatics::ApplyDamage(Target,Gun.Damage,GetController(),this,nullptr);
        if (!bComputer) ClientHit(Target->bOut);
        if (Target->bOut) ++Kills;
    }
    if (Ammo()==0) ServerReload_Implementation();
}
float ABRCharacter::TakeDamage(float Amount,FDamageEvent const& Event,AController* InstigatorController,AActor* Source)
{
    if (!HasAuthority() || !InMatch() || !FMath::IsFinite(Amount) || Amount<=0) return 0;
    const float Before=HealthComponent->Health;
    HealthComponent->ApplyHealthDelta(-Amount);
    return Before-HealthComponent->Health;
}
void ABRCharacter::HealthChanged(float Amount)
{
    if (!HasAuthority() || Amount>0 || bOut) return;
    bOut=true;
    if (Ride) Ride->Leave(true);
    bDropped=false;
    ReloadEnd=0;
    UpdateMotion();
    ForceNetUpdate();
}
void ABRCharacter::ResetRound(const FVector& Position)
{
    if (Ride) Ride->Leave(true);
    bOut=bFlat=bDropped=bRunning=false;
    Lean=0;
    Kills=Slot=0;
    Reserve=120;
    Drinks=Kits=1;
    NextShot=ReloadEnd=BoostEnd=0;
    Rounds.Reset();
    for (const auto& Gun:Northshore::Arsenal) Rounds.Add(Gun.Magazine);
    HealthComponent->ResetHealth();
    UnCrouch();
    GetCharacterMovement()->StopMovementImmediately();
    SetActorLocation(Position,false,nullptr,ETeleportType::TeleportPhysics);
    UpdateMotion();
    RefreshLook();
    ForceNetUpdate();
}
void ABRCharacter::DropAt(const FVector& Position)
{
    ResetRound(Position+FVector(0,0,7350));
    bDropped=true;
    GetCharacterMovement()->SetMovementMode(MOVE_Falling);
    UpdateMotion();
    ForceNetUpdate();
}
void ABRCharacter::Think()
{
    if (!CanAct()) return;
    auto* State=GetWorld()->GetGameState<ABRMatchState>();
    FVector Goal=-GetActorLocation();
    Goal.Z=0;
    const float Radius=Northshore::Radius(Clock()-State->PlayTime);
    const bool bDanger=Goal.Size2D()>Radius*.83;
    ABRCharacter* Best=nullptr;
    double Nearest=22000;
    const FVector Eyes=GetActorLocation()+FVector(0,0,55);
    for (TActorIterator<ABRCharacter> It(GetWorld());It;++It)
    {
        if (*It==this || !It->InMatch() || It->bDropped) continue;
        const FVector Delta=It->GetActorLocation()-Eyes;
        if (Delta.Size()>=Nearest) continue;
        FHitResult H;
        const bool bHit=GetWorld()->LineTraceSingleByChannel(H,Eyes,It->GetActorLocation(),ECC_Visibility,
            FCollisionQueryParams(SCENE_QUERY_STAT(Sight),false,this));
        if (bHit && H.GetActor()!=*It && H.GetActor()!=It->Ride.Get()) continue;
        Best=*It;
        Nearest=Delta.Size();
    }
    if (Best)
    {
        const FVector To=(Best->GetActorLocation()-Eyes).GetSafeNormal();
        SetActorRotation(FRotator(0,To.Rotation().Yaw,0));
        FireOnce(FMath::VRandCone(To,.033f));
        if (!bDanger) Goal=Nearest>1200 ? To : GetActorRightVector()*FMath::Sin(Clock()*2);
    }
    else if (!bDanger) Goal+=FVector(1400*FMath::Sin(Clock()),1400*FMath::Cos(Clock()),0);
    DesiredMove=Goal.GetSafeNormal2D();
    if (GetVelocity().Size2D()<45 && !GetCharacterMovement()->IsFalling())
    {
        DesiredMove=DesiredMove.RotateAngleAxis(65,FVector::UpVector);
        Jump();
    }
    if (!Best && !DesiredMove.IsNearlyZero()) SetActorRotation(DesiredMove.Rotation());
    if (HealthComponent->Health<44 && Kits>0) ServerUse_Implementation(1);
}

void ABRCharacter::Tick(float Dt)
{
    Super::Tick(Dt);
    const float Now=Clock();
    Animate(Dt);
    if (IsLocallyControlled() && !bComputer)
    {
        if (bHeld && Northshore::Arsenal[Slot].Automatic) LocalShot();
        if (Ride && Now>=NextDrive)
        {
            ServerDrive(DriveForward,DriveRight);
            NextDrive=Now+.06f;
        }
        DriveForward=DriveRight=0;
    }
    if (InventoryTotal>=0 && (Kits+Drinks+Reserve)>InventoryTotal) PlayFX(8);
    InventoryTotal=Kits+Drinks+Reserve;
    if (ReloadEnd>0 && !bReloadSound) PlayFX(7);
    bReloadSound=ReloadEnd>0;
    if (CanAct() && GetVelocity().Size2D()>127 && !GetCharacterMovement()->IsFalling() && Now>=NextFootstep)
    {
        PlayFX(6);
        if (HasAuthority()) if (auto* GM=GetWorld()->GetAuthGameMode<ABRGameMode>()) GM->EmitNoise(this,false);
        NextFootstep=Now+(bRunning?.26f:.42f);
    }
    if (!HasAuthority() || !InMatch()) return;
    if (bDropped)
    {
        if (!GetCharacterMovement()->IsFalling()) { bDropped=false; UpdateMotion(); }
        else GetCharacterMovement()->Velocity.Z=FMath::Max(-850.0,GetCharacterMovement()->Velocity.Z);
    }
    if (ReloadEnd>0 && Now>=ReloadEnd && Rounds.IsValidIndex(Slot))
    {
        const int32 Count=Northshore::Refill(Ammo(),Northshore::Arsenal[Slot].Magazine,Reserve);
        Reserve-=Count;
        Rounds[Slot]+=Count;
        ReloadEnd=0;
    }
    if (bComputer && CanAct())
    {
        if (Now>=NextDecision) { Think(); NextDecision=Now+FMath::FRandRange(.26f,.45f); }
        AddMovementInput(DesiredMove,.87f,true);
    }
}
