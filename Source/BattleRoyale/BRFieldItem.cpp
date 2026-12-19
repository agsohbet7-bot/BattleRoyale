#include "BRFieldItem.h"
#include "BRCharacter.h"
#include "BRRules.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/World.h"
#include "Net/UnrealNetwork.h"

ABRCluster::ABRCluster()
{
    Instances = CreateDefaultSubobject<UHierarchicalInstancedStaticMeshComponent>(TEXT("Instances"));
    SetRootComponent(Instances);
    Instances->SetMobility(EComponentMobility::Static);
}

ABRFieldItem::ABRFieldItem()
{
    bReplicates = true;
    SetReplicateMovement(true);
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.bStartWithTickEnabled = false;
    Hull = CreateDefaultSubobject<UBoxComponent>(TEXT("Hull"));
    SetRootComponent(Hull);
    Hull->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Model = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Model"));
    Model->SetupAttachment(Hull);
    Model->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void ABRFieldItem::BeginPlay()
{
    Super::BeginPlay();
    Initial = GetActorTransform();
    if (Kind < 3) { OnRep_Taken(); return; }
    // The pivot is at the wheels. Sweep the raised hull rather than the ground plane.
    Hull->SetBoxExtent(Kind == 5 ? FVector(88,31,64) : Kind == 6 ? FVector(266,107,70) : FVector(217,96,78));
    Hull->SetCollisionProfileName(TEXT("BlockAllDynamic"));
    Hull->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    Model->SetRelativeLocation(FVector(0,0,-100));
    if (HasAuthority())
    {
        Initial.AddToTranslation(FVector(0,0,100));
        SetActorTransform(Initial);
    }
}
void ABRFieldItem::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(ABRFieldItem, Driver);
    DOREPLIFETIME(ABRFieldItem, bTaken);
}
void ABRFieldItem::OnRep_Taken() { Model->SetVisibility(!bTaken); }
void ABRFieldItem::Consume()
{
    if (!HasAuthority() || Kind >= 3) return;
    bTaken = true;
    OnRep_Taken();
    ForceNetUpdate();
}
void ABRFieldItem::ResetItem()
{
    if (!HasAuthority()) return;
    Leave(true);
    SetActorTransform(Initial);
    bTaken = false;
    OnRep_Taken();
    ForceNetUpdate();
}
bool ABRFieldItem::Board(ABRCharacter* C)
{
    if (!HasAuthority() || Kind < 3 || !C || C->Ride || IsValid(Driver) ||
        FVector::DistSquared(C->GetActorLocation(), GetActorLocation()) > FMath::Square(545.f)) return false;
    Driver = C;
    C->SetRide(this);
    C->AttachToActor(this,FAttachmentTransformRules::SnapToTargetNotIncludingScale);
    SetActorTickEnabled(true);
    Control(0,0);
    ForceNetUpdate();
    return true;
}
bool ABRFieldItem::Leave(bool bForce)
{
    if (!HasAuthority()) return false;
    if (IsValid(Driver))
    {
        FVector Exit = GetActorLocation()+FVector(0,0,225);
        bool bFound = false;
        FCollisionQueryParams Query(SCENE_QUERY_STAT(ExitCar),false,this);
        Query.AddIgnoredActor(Driver);
        for (float Offset : {185.f,-185.f,316.f,-316.f,445.f,-445.f})
        {
            const FVector Side = GetActorLocation()+GetActorRightVector()*Offset;
            FHitResult Floor;
            if (!GetWorld()->LineTraceSingleByChannel(Floor,Side+FVector(0,0,265),Side-FVector(0,0,415),ECC_Visibility,Query)
                || Floor.ImpactNormal.Z < .72 || Floor.ImpactPoint.Z < -15) continue;
            const FVector Try = Floor.ImpactPoint+FVector(0,0,106);
            if (GetWorld()->OverlapBlockingTestByChannel(Try,FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(42,96),Query)) continue;
            Exit = Try;
            bFound = true;
            break;
        }
        if (!bFound && !bForce) return false;
        Driver->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
        Driver->SetActorLocation(Exit);
        Driver->SetRide(nullptr);
    }
    Speed = Drive = Steering = 0;
    Driver = nullptr;
    SetActorTickEnabled(false);
    ForceNetUpdate();
    return true;
}
void ABRFieldItem::Control(float Forward, float Right)
{
    Drive = FMath::Clamp(Forward,-1.f,1.f);
    Steering = FMath::Clamp(Right,-1.f,1.f);
    LastControl = GetWorld()->GetTimeSeconds();
}
void ABRFieldItem::Tick(float Dt)
{
    Super::Tick(Dt);
    if (!HasAuthority()) return;
    if (!IsValid(Driver)) { Leave(true); return; }
    if (GetWorld()->GetTimeSeconds()-LastControl > .35f) Drive = Steering = 0;
    const float Goal = Northshore::DriveSpeed(Kind)*Drive*(Drive<0 ? .44f : 1.f);
    Speed=FMath::FInterpConstantTo(Speed,Goal,Dt,Drive == 0 ? 1600.f : 930.f);
    FRotator Facing=GetActorRotation();
    Facing.Yaw+=Steering*Dt*(Speed<0 ? -1.f : 1.f)*(Kind==6 ? 56.f : 89.f);
    FVector Dest=GetActorLocation()+Facing.Vector()*Speed*Dt;
    FHitResult Hit;
    FCollisionQueryParams Query(SCENE_QUERY_STAT(RoadHeight),false,this);
    Query.AddIgnoredActor(Driver);
    const bool Ground=GetWorld()->LineTraceSingleByChannel(Hit,Dest+FVector(0,0,60),Dest-FVector(0,0,250),ECC_WorldStatic,Query);
    if (Kind==6)
    {
        if (Ground && Hit.ImpactPoint.Z > -22) { Speed=0; return; }
        Dest.Z=100;
    }
    else
    {
        if (!Ground || Hit.ImpactPoint.Z < -15 || Hit.ImpactNormal.Z < .74 ||
            FMath::Abs(Hit.ImpactPoint.Z+100-Dest.Z)>70) { Speed=0; return; }
        Dest.Z=Hit.ImpactPoint.Z+100;
    }
    FHitResult Sweep;
    SetActorLocationAndRotation(Dest,Facing,true,&Sweep);
    if (Sweep.bBlockingHit) Speed=0;
}
