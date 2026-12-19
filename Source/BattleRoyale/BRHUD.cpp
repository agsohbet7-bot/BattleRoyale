#include "BRHUD.h"
#include "BRMobileController.h"
#include "BRMatchState.h"
#include "BRCharacter.h"
#include "BRRules.h"
#include "BRMap.inl"
#include "BRHealthComponent.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/PlayerState.h"

namespace BRUI
{
const FLinearColor White(.98f,.98f,.94f,1);
const FLinearColor Accent(1,.562f,.082f,1);
const FLinearColor Cool(.154f,.87f,.79f,1);
const FLinearColor Danger(1,.115f,.055f,1);
const FLinearColor Dark(.012f,.024f,.031f,.75f);
FVector2D Polar(float Angle,float Radius)
{
    float R=FMath::DegreesToRadians(Angle);
    return FVector2D(FMath::Sin(R),-FMath::Cos(R))*Radius;
}
}
void ABRHUD::TextAt(const FString& Label,FVector2D P,float Size,FLinearColor Color)
{
    UFont* Font=GEngine->GetMediumFont();
    float W=0,H=0;
    GetTextSize(Label,W,H,Font,Size);
    DrawText(Label,BRUI::Dark,P.X-W*.5+1,P.Y-H*.5+1,Font,Size);
    DrawText(Label,Color,P.X-W*.5,P.Y-H*.5,Font,Size);
}
void ABRHUD::Ring(FVector2D Center,float Radius,FLinearColor Color,float Width)
{
    FVector2D Previous=Center+BRUI::Polar(0,Radius);
    for (int32 I=1;I<=32;++I)
    {
        FVector2D Point=Center+BRUI::Polar(11.25f*I,Radius);
        DrawLine(Previous.X,Previous.Y,Point.X,Point.Y,Color,Width);
        Previous=Point;
    }
}
void ABRHUD::DrawHUD()
{
    Super::DrawHUD();
    using namespace BRUI;
    using K=EBRKey;
    auto* PC=Cast<ABRMobileController>(GetOwningPlayerController());
    auto* State=GetWorld()->GetGameState<ABRMatchState>();
    if (!PC || !Canvas || !State || !PC->Profile) return;
    const float W=Canvas->SizeX,H=Canvas->SizeY,U=FMath::Min(W/960,H/540);
    const FVector2D Middle(W*.5,H*.5);
    const float Now=State->GetServerWorldTimeSeconds();
    auto* C=Cast<ABRCharacter>(PC->GetPawn());
    if (State->Phase==EBRPhase::Finished)
    {
        DrawRect(Dark,0,H*.34,W,H*.32);
        TextAt(TEXT("SONUÇ"),FVector2D(W*.5,H*.414),U*1.48,Accent);
        TextAt(State->WinnerName,Middle,2*U,White);
        TextAt(FString::Printf(TEXT("Lobiye dönüş   %d"),FMath::CeilToInt(State->ReturnTime-Now)),FVector2D(W*.5,H*.59),U,White);
        return;
    }
    if (!C || C->bOut)
    {
        TextAt(C ? TEXT("ELENDİN") : TEXT("SONRAKİ TUR BEKLENİYOR"),Middle,2*U,Accent);
        TextAt(FString::Printf(TEXT("Kalan oyuncu   %d"),State->AlivePlayers),Middle+FVector2D(0,44*U),U,White);
        return;
    }
    if (State->Phase==EBRPhase::Warmup)
    {
        TextAt(FString::Printf(TEXT("İNİŞE   %02d"),FMath::Max(0,FMath::CeilToInt(State->PlayTime-Now))),Middle,2.32f*U,Accent);
        return;
    }
    if (State->Phase==EBRPhase::Lobby)
    {
        DrawRect(Dark,0,0,W*.327,H);
        DrawRect(Dark,W*.327,H*.638,W*.673,H*.362);
        DrawRect(Accent,W*.058,H*.11,52*U,4*U);
        TextAt(TEXT("NORTHSHORE"),FVector2D(W*.165,H*.197),1.96*U,White);
        const TCHAR* Style[]={TEXT("ŞEHİR"),TEXT("ORMAN"),TEXT("ÇÖL"),TEXT("KIŞ")};
        TextAt(Style[C->Look/2],FVector2D(W*.165,H*.302),1.33*U,Accent);
        TextAt(PC->GetNetMode()==NM_Standalone?TEXT("SOLO   /   YEREL AĞ"):TEXT("YEREL AĞ"),FVector2D(W*.165,H*.396),U,White);
        TextAt(TEXT("KUR   •   Oda aç       KATIL   •   IPv4"),FVector2D(W*.165,H*.56),.86*U,Cool);
        if (PC->bRoster)
        {
            DrawRect(Dark,W*.642,H*.079,W*.311,H*.54);
            TextAt(TEXT("OYUNCULAR   /   +ID FAVORİ"),FVector2D(W*.795,H*.125),U,Accent);
            int32 Row=0;
            for (APlayerState* P:State->PlayerArray)
            {
                if (!P || Row>=8) continue;
                const FString Name=P->GetPlayerName();
                const FString ID=FString::FromInt(P->GetPlayerId());
                if (!PC->Search.IsEmpty() && !Name.Contains(PC->Search) && ID!=PC->Search) continue;
                TextAt(ID+TEXT("   ")+Name.Left(18),FVector2D(W*.795,H*(.181+.051*Row++)),U,
                    PC->Profile->Friends.Contains(Name)?Cool:White);
            }
        }
    }
    else
    {
        const FVector Pos=C->GetActorLocation();
        const float Radius=Northshore::Radius(Now-State->PlayTime);
        const bool Outside=Pos.Size2D()>Radius;
        const float HP=FMath::Clamp(C->HealthComponent->Health/100.f,0.f,1.f);
        DrawRect(Dark,W*.05,H*.044,269*U,56*U);
        TextAt(FString::Printf(TEXT("KALAN  %02d     SKOR  %02d     %dm"),State->AlivePlayers,C->Kills,
                FMath::RoundToInt(Radius*.01f)),FVector2D(W*.05+135*U,H*.044+20*U),1.07*U,White);
        DrawRect(HP<.32 ? Danger:Cool,W*.05+13*U,H*.044+37*U,242*U*HP,8*U);
        if (Outside) TextAt(TEXT("ALANA DÖN"),FVector2D(W*.5,H*.17),1.47*U,Danger);
        const FVector2D Map(W*.857,H*.188);
        const float R=67*U;
        DrawRect(Dark,Map.X-R-4*U,Map.Y-R-4*U,2*R+8*U,2*R+8*U);
        auto Paint=[&](const BRMap::Line& Path,FLinearColor Color,float Weight)
        {
            const float Step=R/2000;
            DrawLine(Map.X+Path.X0*Step,Map.Y+Path.Y0*Step,Map.X+Path.X1*Step,Map.Y+Path.Y1*Step,Color,Weight);
        };
        for (auto& Row:BRMap::Ground) Paint(Row,FLinearColor(.066f,.151f,.1f,.96f),R*.022f);
        for (auto& Road:BRMap::Roads) Paint(Road,FLinearColor(.56f,.57f,.42f,.8f),U);
        for (auto& Town:BRMap::Towns) Paint(Town,FLinearColor(.92f,.82f,.66f,.8f),3*U);
        for (int32 I=-1;I<2;++I)
        {
            FLinearColor Grid(.32,.55,.6,.33);
            DrawLine(Map.X+I*R*.5,Map.Y-R,Map.X+I*R*.5,Map.Y+R,Grid,U);
            DrawLine(Map.X-R,Map.Y+I*R*.5,Map.X+R,Map.Y+I*R*.5,Grid,U);
        }
        Ring(Map,R*Radius/200000,Cool,U*1.45);
        const FVector2D Self=Map+FVector2D(Pos.Y,-Pos.X)*(R/200000);
        const FVector2D Tip=Self+Polar(PC->GetControlRotation().Yaw,12*U);
        DrawLine(Self.X,Self.Y,Tip.X,Tip.Y,Accent,3*U);
        DrawRect(White,Self.X-3*U,Self.Y-3*U,6*U,6*U);
        for (const auto& Cue:PC->Sounds)
        {
            FVector2D P=Self+Polar(Cue.Angle,19*U);
            TextAt(Cue.bShot?TEXT("!"):TEXT("·"),P,1.69*U,Cue.bShot?Danger:Accent);
        }
        if (C->bDropped) TextAt(TEXT("PARAŞÜT  /  YÖN VER"),FVector2D(W*.5,H*.77),1.37*U,White);
        else if (!C->Ride)
        {
            for (int32 I=0;I<4;++I)
            {
                auto A=Middle+Polar(I*90,5*U);
                auto B=Middle+Polar(I*90,14*U);
                DrawLine(A.X,A.Y,B.X,B.Y,White,1.61*U);
                if (C->HitUntil>Now)
                {
                    A=Middle+Polar(I*90+45,9*U);
                    B=Middle+Polar(I*90+45,19*U);
                    DrawLine(A.X,A.Y,B.X,B.Y,C->bLastDowned?Danger:Accent,3*U);
                }
            }
            if (C->bADS) Ring(Middle,.217*H,Dark,4*U);
            const auto& Gun=Northshore::Arsenal[C->Slot];
            const FString Label=C->ReloadEnd>Now ? TEXT("DOLDURULUYOR") : UTF8_TO_TCHAR(Gun.Label);
            TextAt(FString::Printf(TEXT("%s    %d / %d     •     %d KİT    %d ENERJİ"),*Label,C->Ammo(),C->Reserve,C->Kits,C->Drinks),
                FVector2D(W*.5,H*.708),1.028*U,C->BoostEnd>Now?Cool:White);
        }
    }
    TArray<FBRButton> Buttons;
    PC->Buttons(Buttons);
    for (const FBRButton& B:Buttons)
    {
        const bool Bright=B.Key==K::Start || B.Key==K::Shoot;
        const bool Active=(B.Key==K::Gyro && PC->Profile->bGyro) || (B.Key==K::Aim && C->bADS)
            || (B.Key==K::Prone && C->bFlat) || (B.Key==K::Sprint && C->bRunning);
        const FLinearColor Tint=Active?Cool:Bright?Accent:White;
        const float R=B.Radius;
        Ring(B.Position,R*.719f,Dark,R*.555f);
        Ring(B.Position,R*.284f,Dark,R*.566f);
        Ring(B.Position,R,Tint,(Bright?3.4:1.3)*U);
        if (B.Key==K::Walk)
        {
            const FVector2D Center=B.Position+FVector2D(PC->Stick.X,-PC->Stick.Y)*R*.64f;
            Ring(Center,R*.221f,Cool,R*.243f);
        }
        else TextAt(B.Label,B.Position,(Bright?1.2f:.85f)*U,Tint);
    }
}
