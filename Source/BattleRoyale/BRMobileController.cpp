#include "BRMobileController.h"
#include "BRCharacter.h"
#include "BRMatchState.h"
#include "BRGameMode.h"
#include "Engine/World.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/PlayerState.h"
#include "Kismet/GameplayStatics.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Framework/Application/SlateApplication.h"

void ABRMobileController::BeginPlay()
{
    Super::BeginPlay();
    if (!IsLocalController()) return;
    Profile=Cast<UBRProfile>(UGameplayStatics::LoadGameFromSlot(TEXT("Northshore"),0));
    if (!Profile) Profile=NewObject<UBRProfile>(this);
    SetInputMode(FInputModeGameOnly());
}
void ABRMobileController::SaveProfile()
{
    if (Profile) UGameplayStatics::SaveGameToSlot(Profile,TEXT("Northshore"),0);
}
void ABRMobileController::MobileMove(FVector2D Axis)
{
    if (auto* C=Cast<ABRCharacter>(GetPawn()))
    {
        if (Axis.SizeSquared()>1) Axis.Normalize();
        C->MoveForward(Axis.Y);
        C->MoveRight(Axis.X);
    }
}
void ABRMobileController::MobileLook(FVector2D Delta)
{
    if (IsLocalController()) { AddYawInput(Delta.X); AddPitchInput(Delta.Y); }
}
void ABRMobileController::MobileJump(bool bOn)
{
    if (auto* C=Cast<ABRCharacter>(GetPawn())) { if (bOn) C->DoJump(); else C->StopJumping(); }
}
void ABRMobileController::MobileSprint(bool bOn)
{
    if (auto* C=Cast<ABRCharacter>(GetPawn())) { if (bOn) C->StartSprint(); else C->StopSprint(); }
}
void ABRMobileController::MobileCrouch() { if (auto* C=Cast<ABRCharacter>(GetPawn())) C->ToggleCrouch(); }
void ABRMobileController::ServerReady_Implementation()
{
    if (auto* GM=GetWorld()->GetAuthGameMode<ABRGameMode>()) if (GetPawn()) GM->RequestStart();
}
void ABRMobileController::ClientCue_Implementation(float Bearing,bool bShot)
{
    if (Sounds.Num()>=8) Sounds.RemoveAt(0);
    Sounds.Add(FBRSoundCue{Bearing,GetWorld()->GetTimeSeconds()+(bShot?1.21f:.64f),bShot});
}
void ABRMobileController::FindPlayer(const FString& Query)
{
    bRoster=true;
    Search=Query.Left(32);
}
void ABRMobileController::FriendID(int32 ID)
{
    const auto* State=GetWorld()->GetGameState<ABRMatchState>();
    if (!State || !Profile) return;
    for (APlayerState* P:State->PlayerArray)
    {
        if (!P || P==GetPlayerState<APlayerState>() || P->GetPlayerId()!=ID) continue;
        // These are local bookmarks for a LAN session, without a public identity service.
        const FString Name=P->GetPlayerName();
        if (!Profile->Friends.Remove(Name)) Profile->Friends.AddUnique(Name);
        SaveProfile();
        return;
    }
}
void ABRMobileController::HostMatch()
{
    const auto* S=GetWorld()->GetGameState<ABRMatchState>();
    if (S && S->Phase==EBRPhase::Lobby && GetNetMode()==NM_Standalone)
        UGameplayStatics::OpenLevel(this,TEXT("/Game/Northshore/Maps/NS_Island"),true,TEXT("listen"));
}
void ABRMobileController::JoinMatch(const FString& Address)
{
    const auto* S=GetWorld()->GetGameState<ABRMatchState>();
    if (!S || S->Phase!=EBRPhase::Lobby || GetNetMode()!=NM_Standalone || Address.Len()>15) return;
    TArray<FString> Fields;
    Address.ParseIntoArray(Fields,TEXT("."),false);
    if (Fields.Num()!=4) return;
    for (auto& Entry:Fields)
    {
        if (Entry.IsEmpty() || Entry.Len()>3 || FCString::Atoi(*Entry)>255) return;
        for (const TCHAR C:Entry) if (C<'0' || C>'9') return;
    }
    ClientTravel(Address+TEXT(":7777"),TRAVEL_Absolute);
}
void ABRMobileController::OpenInput(bool bJoin)
{
    UGameViewportClient* View=GetWorld()->GetGameViewport();
    if (!View || bInputOpen) return;
    bInputOpen=true;
    TSharedRef<SEditableTextBox> Box=SNew(SEditableTextBox)
        .HintText(FText::FromString(bJoin ? TEXT("Sunucu IPv4") : TEXT("İsim / ID / +ID favori")))
        .SelectAllTextWhenFocused(true)
        .OnTextCommitted(FOnTextCommitted::CreateWeakLambda(this,[this,bJoin](const FText& Value,ETextCommit::Type Type)
    {
        if (!bInputOpen) return;
        bInputOpen=false;
        if (auto Widget=InputPanel.Pin())
            if (auto* Viewport=GetWorld()->GetGameViewport()) Viewport->RemoveViewportWidgetContent(Widget.ToSharedRef());
        SetInputMode(FInputModeGameOnly());
        if (Type==ETextCommit::OnCleared) return;
        const FString Query=Value.ToString().TrimStartAndEnd();
        if (bJoin) JoinMatch(Query);
        else if (Query.StartsWith(TEXT("+"))) FriendID(FCString::Atoi(*Query.Mid(1)));
        else FindPlayer(Query);
    }));
    TSharedRef<SWidget> Panel=SNew(SBox).HAlign(HAlign_Center).VAlign(VAlign_Center)
        [ SNew(SBorder).Padding(16)[ SNew(SBox).WidthOverride(310).HeightOverride(48)[Box] ] ];
    InputPanel=Panel;
    View->AddViewportWidgetContent(Panel,100);
    FInputModeGameAndUI Mode;
    Mode.SetWidgetToFocus(Box);
    SetInputMode(Mode);
    FSlateApplication::Get().SetKeyboardFocus(Box,EFocusCause::SetDirectly);
}

void ABRMobileController::Buttons(TArray<FBRButton>& Out) const
{
    using K=EBRKey;
    auto Add=[&](K Key,double X,double Y,float R,const TCHAR* Label)
    {
        Out.Add(FBRButton{Key,FVector2D(X*Width,Y*Height),R*Unit,Label});
    };
    const auto* S=GetWorld()->GetGameState<ABRMatchState>();
    const auto* C=Cast<ABRCharacter>(GetPawn());
    if (!S || !C || C->bOut) return;
    if (S->Phase==EBRPhase::Lobby)
    {
        Add(K::Body,.105,.81,40,TEXT("TİP"));
        Add(K::Suit,.231,.81,40,TEXT("KIYAFET"));
        Add(K::List,.38,.81,40,TEXT("EKİP"));
        if (GetNetMode()==NM_Standalone)
        {
            Add(K::Host,.544,.81,40,TEXT("KUR"));
            Add(K::Join,.673,.81,40,TEXT("KATIL"));
        }
        Add(K::Start,.868,.804,59,TEXT("BAŞLA"));
        return;
    }
    if (S->Phase!=EBRPhase::Playing) return;
    Add(K::Walk,.155,.714,76,TEXT(""));
    Add(K::Gyro,.669,.091,31,TEXT("JİRO"));
    if (C->bDropped) return;
    Add(K::Use,.708,.71,36,C->Ride?TEXT("İN"):TEXT("AL/BİN"));
    if (C->Ride) return;
    Add(K::Shoot,.872,.6,57,TEXT("ATEŞ"));
    Add(K::Aim,.752,.468,41,TEXT("NİŞAN"));
    Add(K::Jump,.919,.824,35,TEXT("ZIPLA"));
    Add(K::Crouch,.817,.862,32,TEXT("EĞİL"));
    Add(K::Prone,.714,.895,30,TEXT("YAT"));
    Add(K::Sprint,.145,.429,34,TEXT("KOŞ"));
    Add(K::Heal,.288,.864,32,TEXT("KİT"));
    Add(K::Drink,.288,.688,32,TEXT("ENERJİ"));
    Add(K::Switch,.578,.858,35,TEXT("SİLAH"));
    Add(K::Reload,.458,.858,35,TEXT("DOLDUR"));
    Add(K::LeanL,.582,.533,30,TEXT("SOL"));
    Add(K::LeanR,.661,.533,30,TEXT("SAĞ"));
}
void ABRMobileController::Press(EBRKey Key,bool bDown)
{
    using K=EBRKey;
    auto* C=Cast<ABRCharacter>(GetPawn());
    if (!C || !Profile) return;
    if (Key==K::Shoot) { if (bDown) C->FireStart(); else C->FireStop(); }
    if (Key==K::Jump) MobileJump(bDown);
    if (!bDown) return;
    switch (Key)
    {
    case K::Start: bRoster=false; ServerReady(); break;
    case K::Body: case K::Suit:
        Profile->Look=Key==K::Body ? Profile->Look^1 : (Profile->Look+2)%8;
        C->ServerLook(Profile->Look);
        SaveProfile();
        break;
    case K::List: bRoster=!bRoster; if (bRoster) OpenInput(false); break;
    case K::Host: HostMatch(); break;
    case K::Join: OpenInput(true); break;
    case K::Aim: C->ToggleAim(); break;
    case K::Reload: C->ServerReload(); break;
    case K::Switch: C->ServerSwitch(); break;
    case K::Sprint: MobileSprint(!C->bRunning); break;
    case K::Crouch: MobileCrouch(); break;
    case K::Prone: C->ServerProne(); break;
    case K::Use: C->ServerUse(0); break;
    case K::Heal: C->ServerUse(1); break;
    case K::Drink: C->ServerUse(2); break;
    case K::LeanL: C->ServerLean(-1); break;
    case K::LeanR: C->ServerLean(1); break;
    case K::Gyro: Profile->bGyro=!Profile->bGyro; SaveProfile(); break;
    default: break;
    }
}
void ABRMobileController::PlayerTick(float Dt)
{
    Super::PlayerTick(Dt);
    if (!IsLocalController() || !Profile || bInputOpen) return;
    auto* C=Cast<ABRCharacter>(GetPawn());
    if (!C) return;
    if (LastAvatar.Get()!=C)
    {
        LastAvatar=C;
        C->ServerLook(Profile->Look%8);
    }
    int32 SX=0,SY=0;
    GetViewportSize(SX,SY);
    if (SX<1 || SY<1) return;
    Width=SX; Height=SY; Unit=FMath::Min(Height/540.f,Width/960.f);
    const float Now=GetWorld()->GetTimeSeconds();
    Sounds.RemoveAll([Now](const FBRSoundCue& Cue){return Cue.End<=Now;});
    using K=EBRKey;
    if (WasInputKeyJustPressed(EKeys::Enter)) Press(K::Start,true);
    if (WasInputKeyJustPressed(EKeys::F)) Press(K::Use,true);
    if (WasInputKeyJustPressed(EKeys::H)) Press(K::Heal,true);
    if (WasInputKeyJustPressed(EKeys::B)) Press(K::Drink,true);
    if (WasInputKeyJustPressed(EKeys::Q)) Press(K::LeanL,true);
    if (WasInputKeyJustPressed(EKeys::E)) Press(K::LeanR,true);
    if (WasInputKeyJustPressed(EKeys::One)) Press(K::Body,true);
    if (WasInputKeyJustPressed(EKeys::Two)) Press(K::Suit,true);
    Stick=FVector2D::ZeroVector;
    TArray<FBRButton> Keys;
    Buttons(Keys);
    for (int32 I=0;I<10;++I)
    {
        float X=0,Y=0;
        bool bPressed=false;
        GetInputTouchState(static_cast<ETouchIndex::Type>(I),X,Y,bPressed);
        FBRFinger& Finger=Fingers[I];
        if (!bPressed)
        {
            if (Finger.Key!=K::None) Press(Finger.Key,false);
            Finger.Key=K::None;
            continue;
        }
        FVector2D Pos(X,Y);
        if (Finger.Key==K::None)
        {
            Finger.Key=K::Look;
            Finger.Origin=Finger.Last=Pos;
            for (const auto& Button:Keys)
            {
                if (FVector2D::Distance(Pos,Button.Position)>Button.Radius) continue;
                Finger.Key=Button.Key;
                Finger.Origin=Button.Position;
                break;
            }
            Press(Finger.Key,true);
        }
        if (Finger.Key==K::Walk)
        {
            Stick=(Pos-Finger.Origin)/(67*Unit);
            if (Stick.SizeSquared()>1) Stick.Normalize();
            MobileMove(FVector2D(Stick.X,-Stick.Y));
        }
        if (Finger.Key==K::Look || Finger.Key==K::Shoot)
        {
            FVector2D Delta=(Pos-Finger.Last)*((C->bADS?.068:.157)/Unit);
            MobileLook(FVector2D(Delta.X,Delta.Y));
        }
        Finger.Last=Pos;
    }
    if (Profile->bGyro && C->InMatch())
    {
        FVector Tilt,RotationRate,Gravity,Acceleration;
        GetInputMotionState(Tilt,RotationRate,Gravity,Acceleration);
        if (!RotationRate.ContainsNaN())
            MobileLook(FVector2D(-RotationRate.Z,RotationRate.X)*FMath::Min(Dt,.066f)*(C->bADS?24:46));
    }
}
