// Development-only packaged-game regression. Enable with -ExecCmds="Morden.PackageTest".
#include "CoreMinimal.h"

#if !UE_BUILD_SHIPPING && !UE_BUILD_TEST
#include "Animation/AnimInstance.h"
#include "Blueprint/UserWidget.h"
#include "Components/Button.h"
#include "Components/WidgetSwitcher.h"
#include "Containers/Ticker.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerStart.h"
#include "GameFramework/PlayerInput.h"
#include "HAL/IConsoleManager.h"
#include "HAL/FileManager.h"
#include "InputAction.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "MordenBossCharacter.h"
#include "MordenTutorialVine.h"
#include "Project_MordenCharacter.h"
#include "Project_MordenGameMode.h"
#include "UObject/UnrealType.h"
#include "UObject/UObjectIterator.h"
#include "UnrealClient.h"

namespace
{
using Phase = EMordenGamePhase;
using Action = EMordenActionState;
using Lesson = EMordenLesson;

template <typename Property, typename Object>
auto Read(Object* Owner, const TCHAR* Name)
{
    const Property* Field = FindFProperty<Property>(Owner->GetClass(), Name);
    check(Field);
    return Field->GetPropertyValue_InContainer(Owner);
}

template <typename T>
T* ReadObject(UObject* Owner, const TCHAR* Name)
{
    const FObjectPropertyBase* Field = FindFProperty<FObjectPropertyBase>(Owner->GetClass(), Name);
    return Field ? Cast<T>(Field->GetObjectPropertyValue_InContainer(Owner)) : nullptr;
}

uint8 ReadEnum(UObject* Owner, const TCHAR* Name)
{
    const FEnumProperty* Field = FindFProperty<FEnumProperty>(Owner->GetClass(), Name);
    check(Field);
    return static_cast<uint8>(Field->GetUnderlyingProperty()->GetUnsignedIntPropertyValue(Field->ContainerPtrToValuePtr<void>(Owner)));
}

struct FPackageRoute
{
    UWorld* World = nullptr;
    AProject_MordenGameMode* Mode = nullptr;
    AProject_MordenCharacter* Player = nullptr;
    AMordenBossCharacter* Boss = nullptr;
    APlayerController* Controller = nullptr;
    UEnhancedInputLocalPlayerSubsystem* Input = nullptr;
    TMap<FString, const UInputAction*> Actions;
    struct FStep
    {
        FString Label;
        TFunction<bool()> Tick;
        double Timeout;
    };
    TArray<FStep> Steps;
    int32 Index = 0;
    double Started = 0;
    bool Failed = false;
    float PreviousBossHealth = 300;
    double DashStart = -1;
    bool Rolled = false;
    bool Queued = true;
    FVector EndPosition;
    TArray<uint8> EndingStages;
    TMap<Phase,TArray<double>> FrameTimesByPhase;
    double LastFrameAt = 0.0;
    FString CaptureDir;
    FString PendingCapture;
    TSet<FString> CapturedScreens;
    double CapturePhaseStarted = 0.0;
    bool bFocusTest = false;

    bool CaptureScreens()
    {
        if (CaptureDir.IsEmpty()) { return true; }
        const Phase Current = Mode->GetCurrentPhase();
        FString Label = UEnum::GetValueAsString(Current).Replace(TEXT("EMordenGamePhase::"), TEXT(""));
        double Delay = 0.4;
        if (Current == Phase::Ending)
        {
            Label = UEnum::GetValueAsString(static_cast<EMordenEndingStage>(ReadEnum(Mode, TEXT("EndingStage"))))
                .Replace(TEXT("EMordenEndingStage::"), TEXT(""));
            Delay = Label == TEXT("Cinematic") ? 3.0 : 1.0;
        }
        else if (Current == Phase::BossIntro || Current == Phase::Combat) { Delay = 2.0; }
        else if (Current == Phase::FirstParry) { Delay = 0.15; }
        if (PendingCapture != Label)
        {
            PendingCapture = Label;
            CapturePhaseStarted = FPlatformTime::Seconds();
        }
        if (FPlatformTime::Seconds() - CapturePhaseStarted > Delay + 5.0 && FScreenshotRequest::IsScreenshotRequested())
        {
            Require(false, TEXT("screenshot capture timeout"));
            return false;
        }
        if (CapturedScreens.Contains(Label)) { return !FScreenshotRequest::IsScreenshotRequested(); }
        if (FPlatformTime::Seconds() - CapturePhaseStarted < Delay || FScreenshotRequest::IsScreenshotRequested()) { return false; }
        const FString Path = FPaths::Combine(CaptureDir, Label + TEXT(".png"));
        FScreenshotRequest::RequestScreenshot(Path, true, false);
        CapturedScreens.Add(Label);
        UE_LOG(LogTemp, Display, TEXT("PACKAGE_CAPTURE %s"), *Path);
        return false;
    }

    void RecordPerformance()
    {
        const double Now = FPlatformTime::Seconds();
        const Phase Current = Mode->GetCurrentPhase();
        if (LastFrameAt > 0.0 && Now > LastFrameAt)
        {
            FrameTimesByPhase.FindOrAdd(Current).Add((Now - LastFrameAt) * 1000.0);
        }
        LastFrameAt = Now;
        if (Current == Phase::Ending)
        {
            const uint8 Stage = ReadEnum(Mode, TEXT("EndingStage"));
            if (EndingStages.IsEmpty() || EndingStages.Last() != Stage)
            {
                EndingStages.Add(Stage);
                UE_LOG(LogTemp, Display, TEXT("PACKAGE_ENDING %.2f %s"), Clock(),
                    *UEnum::GetValueAsString(static_cast<EMordenEndingStage>(Stage)));
            }
        }
    }

    void ReportPerformance()
    {
        for (auto& Pair : FrameTimesByPhase)
        {
            TArray<double>& Samples = Pair.Value;
            if (Samples.IsEmpty()) { continue; }
            Samples.Sort();
            double Sum = 0.0;
            for (double Sample : Samples) { Sum += Sample; }
            const int32 SlowCount = FMath::Max(1, FMath::CeilToInt(Samples.Num() * 0.01f));
            double SlowSum = 0.0;
            for (int32 I = Samples.Num() - SlowCount; I < Samples.Num(); ++I) { SlowSum += Samples[I]; }
            UE_LOG(LogTemp, Display, TEXT("PACKAGE_PERF phase=%s frames=%d avg_fps=%.2f low_1pct_fps=%.2f max_ms=%.2f"),
                *UEnum::GetValueAsString(Pair.Key), Samples.Num(), 1000.0 * Samples.Num() / Sum,
                1000.0 * SlowCount / SlowSum, Samples.Last());
        }
    }

    void Require(bool Condition, const TCHAR* Message)
    {
        if (!Condition && !Failed)
        {
            UE_LOG(LogTemp, Error, TEXT("PACKAGE_ROUTE FAIL step=%d: %s location=%s"), Index, Message, *Player->GetActorLocation().ToString());
            Failed = true;
        }
    }
    float HP() const { return Read<FFloatProperty>(Player, TEXT("CurrentHealth")); }
    float BossHP() const { return Read<FFloatProperty>(Boss, TEXT("CurrentHealth")); }
    double Clock() const { return World->GetTimeSeconds(); }
    bool IsIdle() const { return Player->GetCurrentActionState() == Action::Idle; }
    double Elapsed() const { return FPlatformTime::Seconds() - Started; }
    void Press(const TCHAR* Name, FVector Value = FVector(1,0,0))
    {
        const UInputAction* IA = Actions.FindRef(Name);
        Require(IA != nullptr, TEXT("input action missing"));
        if (IA) Input->InjectInputForAction(IA, FInputActionValue(IA->ValueType, Value), {}, {});
    }
    void Steer(FVector2D Delta)
    {
        const double Angle = FMath::Atan2(Delta.Y, Delta.X) - FMath::DegreesToRadians(Controller->GetControlRotation().Yaw);
        Press(TEXT("Move"), FVector(FMath::Sin(Angle), FMath::Cos(Angle), 0));
    }
    void Add(FString Label, TFunction<bool()> Fn, double Timeout = 8)
    {
        Steps.Add({MoveTemp(Label), MoveTemp(Fn), Timeout});
    }
    void Wait(double Seconds)
    {
        Add(TEXT("wait"), [this,Seconds] { return Elapsed() >= Seconds; }, Seconds + 3);
    }
    void Walk(double X, double Y, double Radius = 45, bool Low = false)
    {
        Add(FString::Printf(TEXT("walk %.0f %.0f"),X,Y), [this,X,Y,Radius,Low]
        {
            const FVector Location = Player->GetActorLocation();
            const FVector2D Delta(X-Location.X,Y-Location.Y);
            if (Low) Press(TEXT("Crouch"));
            if (Delta.Size() <= Radius) return true;
            Steer(Delta);
            return false;
        }, 12);
    }
    void Trigger(const TCHAR* Key)
    {
        Add(Key,[this,Key] { Press(Key); return true; });
    }
    void PhysicalKey(const FKey& Key, EInputEvent Event)
    {
        Controller->InputKey(FInputKeyParams(Key, Event, Event == IE_Released ? 0.0 : 1.0));
    }

    void BuildFocusTest()
    {
        Add(TEXT("start button"), [this]
        {
            UUserWidget* Screen = ReadObject<UUserWidget>(Mode, TEXT("StartScreenWidget"));
            UButton* Button = Screen ? ReadObject<UButton>(Screen, TEXT("StartButton")) : nullptr;
            Require(Screen && Button && Screen->IsInViewport(), TEXT("start UI"));
            if (Button) { Button->OnClicked.Broadcast(); }
            return true;
        });
        Wait(.5);
        Add(TEXT("hold crouch and move"), [this]
        {
            PhysicalKey(EKeys::C, IE_Pressed);
            PhysicalKey(EKeys::W, IE_Pressed);
            return true;
        });
        Add(TEXT("held state"), [this]
        {
            return Player->bIsCrouched && Player->GetVelocity().Size2D() > 20.f;
        });
        Add(TEXT("viewport loses focus"), [this]
        {
            UGameViewportClient* Viewport = GEngine->GameViewport;
            Require(Viewport && Viewport->Viewport, TEXT("game viewport"));
            if (Viewport && Viewport->Viewport) { Viewport->LostFocus(Viewport->Viewport); }
            return true;
        });
        Add(TEXT("released after loss"), [this]
        {
            return !Player->bIsCrouched && Player->GetVelocity().Size2D() < 5.f;
        }, 3);
        Add(TEXT("viewport receives focus"), [this]
        {
            UGameViewportClient* Viewport = GEngine->GameViewport;
            Viewport->ReceivedFocus(Viewport->Viewport);
            PhysicalKey(EKeys::C, IE_Pressed);
            return true;
        });
        Add(TEXT("crouch again"), [this] { return Player->bIsCrouched != 0; }, 3);
        Add(TEXT("release and resume"), [this]
        {
            PhysicalKey(EKeys::C, IE_Released);
            PhysicalKey(EKeys::W, IE_Pressed);
            return true;
        });
        Add(TEXT("move again"), [this]
        {
            if (Player->bIsCrouched || Player->GetVelocity().Size2D() < 20.f) { return false; }
            PhysicalKey(EKeys::W, IE_Released);
            return true;
        }, 3);
    }
    void AwaitState(Action Expected)
    {
        Add(TEXT("action state"),[this,Expected] { return Player->GetCurrentActionState()==Expected; },4);
    }
    bool Guide(int32 Expected)
    {
        for (TObjectIterator<UUserWidget> It; It; ++It)
        {
            if (It->GetWorld()!=World || !It->GetName().StartsWith(TEXT("WBP_KeyGuide_C_")) ||
                !It->IsInViewport() || !It->IsVisible()) continue;
            const UWidgetSwitcher* Switch = Cast<UWidgetSwitcher>(It->GetWidgetFromName(TEXT("Switcher")));
            return Expected>=0 && Switch && Switch->GetActiveWidgetIndex()==Expected;
        }
        return Expected < 0;
    }
    void CheckLesson(Lesson Expected, int32 GuideIndex)
    {
        Add(TEXT("lesson"),[this,Expected,GuideIndex]
        {
            Require(Mode->GetCurrentPhase()==Phase::Tutorial && ReadEnum(Mode,TEXT("CurrentLesson"))==static_cast<uint8>(Expected) && HP()==90 && Guide(GuideIndex),TEXT("tutorial lesson / guide"));
            return true;
        });
    }
    float AttackPosition() const
    {
        UAnimInstance* Anim=Boss->GetMesh()->GetAnimInstance();
        UAnimMontage* Montage=Anim ? Anim->GetCurrentActiveMontage():nullptr;
        return Montage ? Anim->Montage_GetPosition(Montage):-1.f;
    }
    void Build()
    {
        if (!CaptureDir.IsEmpty()) { Wait(.7); }
        Add(TEXT("start button"), [this]
        {
            UUserWidget* Screen=ReadObject<UUserWidget>(Mode,TEXT("StartScreenWidget"));
            UButton* Button=Screen?ReadObject<UButton>(Screen,TEXT("StartButton")):nullptr;
            Require(Mode->GetCurrentPhase()==Phase::StartScreen && Screen && Screen->IsInViewport() && Button,TEXT("start UI"));
            if (Button) Button->OnClicked.Broadcast();
            return true;
        });
        Wait(.5);
        CheckLesson(Lesson::Move,0);
        Walk(-10019,-5310); Walk(-10180,-4470);
        CheckLesson(Lesson::Jump,1);
        for (const FVector2D Point : {FVector2D(-10360,-3860),{-10100,-2280},{-9650,-1550},{-9070,-1090},{-8350,-970},{-7840,-1010},{-7300,-1225}}) Walk(Point.X,Point.Y);
        Trigger(TEXT("Jump")); Walk(-7220,-1285,24);
        Add(TEXT("jump"),[this]{Require(Player->GetCharacterMovement()->IsFalling(),TEXT("jump"));return true;});
        Walk(-6780,-1760); CheckLesson(Lesson::Crouch,2);
        Walk(-6540,-2250); Walk(-6380,-2900); Walk(-6265,-4010);
        Walk(-6185,-4580,25,true);
        Add(TEXT("crouch"),[this]{Press(TEXT("Crouch"));return Player->bIsCrouched != 0;}, 2);
        Walk(-6070,-4870); CheckLesson(Lesson::Roll,3);
        Walk(-5690,-5340); Walk(-5310,-5300); Walk(-4950,-4830); Walk(-4930,-4300);
        Trigger(TEXT("Roll")); AwaitState(Action::Rolling); AwaitState(Action::Idle);
        CheckLesson(Lesson::Roll,3);
        Walk(-4700,-3510); Walk(-4800,-2860); Walk(-4710,-2410);
        CheckLesson(Lesson::Attack,4);
        Walk(-4650,-1400); Walk(-4480,-410); Walk(-4080,0); Walk(-3450,0,22);
        Wait(.3); Trigger(TEXT("Attack")); AwaitState(Action::Attacking); AwaitState(Action::Idle);
        CheckLesson(Lesson::Attack,4);
        Walk(-3390,0,16); Wait(.3);
        for (int32 I=0;I<2;++I)
        {
            Trigger(TEXT("Attack")); AwaitState(Action::Attacking); AwaitState(Action::Idle); Wait(.15);
            if (!I) CheckLesson(Lesson::Attack,4);
        }
        CheckLesson(Lesson::Gate,-1);
        Add(TEXT("arena entrance"),[this]
        {
            if (Mode->GetCurrentPhase()==Phase::Tutorial) { Steer(FVector2D(1,0)); return false; }
            bool bAtStart = false;
            for (TActorIterator<APlayerStart> It(World); It; ++It)
            {
                if (It->PlayerStartTag == TEXT("MordenArenaStart"))
                {
                    bAtStart = FVector::Dist2D(Player->GetActorLocation(), It->GetActorLocation()) < 10.f;
                    break;
                }
            }
            Require(Mode->GetCurrentPhase()==Phase::BossIntro && bAtStart,TEXT("arena intro"));
            return true;
        });
        Add(TEXT("first parry phase"),[this]{return Mode->GetCurrentPhase()==Phase::FirstParry;},15);
        Wait(.22);
        Add(TEXT("slow motion"),[this]{Require(Guide(5) && FMath::IsNearlyEqual(UGameplayStatics::GetGlobalTimeDilation(World),.4f,.01f),TEXT("first parry UI / slow motion"));return true;});
        Add(TEXT("first parry"),[this]{if (Read<FBoolProperty>(Boss,TEXT("bIsAttacking")) && AttackPosition()>.85f){Press(TEXT("Parry"));return true;}return false;});
        Add(TEXT("combat"),[this]{if(Mode->GetCurrentPhase()!=Phase::Combat)return false;Require(HP()==90 && Read<FBoolProperty>(Player,TEXT("bHasEmpoweredThrustOpportunity")),TEXT("first parry result"));return true;},4);
        Trigger(TEXT("Attack"));
        Add(TEXT("first thrust"),[this]{return BossHP()==270;},4);
        Add(TEXT("boss fight"),[this]
        {
            const float Health=BossHP();
            if(Health!=PreviousBossHealth)
            {
                UE_LOG(LogTemp,Display,TEXT("PACKAGE_ROUTE counter player=%.0f boss=%.0f"),HP(),Health);
                Require(PreviousBossHealth-Health==30,TEXT("counter damage"));
                PreviousBossHealth=Health;
                if(Health==0)return true;
            }
            Require(HP()>0 && Mode->GetCurrentPhase()==Phase::Combat,TEXT("combat phase / player HP"));
            if(ReadEnum(Boss,TEXT("CurrentDashState"))==static_cast<uint8>(EMordenDashState::Dashing))
            {
                if(DashStart<0){DashStart=Clock();Rolled=false;}
                if(!Rolled && Clock()-DashStart>=.62 && IsIdle()){Press(TEXT("Roll"));Rolled=true;}
            }
            else DashStart=-1;
            const bool Opportunity=Read<FBoolProperty>(Player,TEXT("bHasEmpoweredThrustOpportunity"));
            if(Opportunity && !Queued)Press(TEXT("Attack"));
            Queued=Opportunity;
            const float Position=AttackPosition();
            if(Read<FBoolProperty>(Boss,TEXT("bIsAttacking")) && IsIdle() && Position>=.85f && Position<.94f)Press(TEXT("Parry"));
            return false;
        },160);
        Add(TEXT("ending"),[this]{if(Mode->GetCurrentPhase()!=Phase::Ending)return false;Require(!ReadObject<UUserWidget>(Mode,TEXT("EndScreenWidget")),TEXT("premature ending screen"));return true;});
        Wait(.8);
        Add(TEXT("ending lock start"),[this]{EndPosition=Player->GetActorLocation();Press(TEXT("Roll"));return true;});
        Add(TEXT("ending movement"),[this]{Steer(FVector2D(1,0));return Elapsed()>.12;});
        Add(TEXT("end screen"),[this]
        {
            if(Mode->GetCurrentPhase()!=Phase::EndScreen)return false;
            UUserWidget* Screen=ReadObject<UUserWidget>(Mode,TEXT("EndScreenWidget"));
            Require(Screen && Screen->IsInViewport() && Controller->bShowMouseCursor && FVector::Dist(EndPosition,Player->GetActorLocation())<1 && Guide(-1),TEXT("ending UI / input lock"));
            const TArray<uint8> Expected = {
                static_cast<uint8>(EMordenEndingStage::Victory), static_cast<uint8>(EMordenEndingStage::Cinematic),
                static_cast<uint8>(EMordenEndingStage::Credits), static_cast<uint8>(EMordenEndingStage::Epilogue)
            };
            Require(EndingStages == Expected, TEXT("ending stage sequence"));
            return true;
        },120);
    }

    bool Tick(float)
    {
        if(!Player)
        {
            for(const FWorldContext& Context:GEngine->GetWorldContexts())
            {
                if(Context.WorldType==EWorldType::Game && Context.World() && Context.World()->HasBegunPlay()){World=Context.World();break;}
            }
            if(!World)return true;
            Mode=Cast<AProject_MordenGameMode>(World->GetAuthGameMode());
            Controller=World->GetFirstPlayerController();
            if(!Controller || !Mode || !Controller->GetPawn())return true;
            Player=Cast<AProject_MordenCharacter>(Controller->GetPawn());
            Boss=Cast<AMordenBossCharacter>(UGameplayStatics::GetActorOfClass(World,AMordenBossCharacter::StaticClass()));
            Input=ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(Controller->GetLocalPlayer());
            if(!Player || !Boss || !Input){UE_LOG(LogTemp,Error,TEXT("PACKAGE_ROUTE FAIL setup"));FPlatformMisc::RequestExitWithStatus(false,1);return false;}
            for(const TCHAR* Key:{TEXT("Move"),TEXT("Jump"),TEXT("Crouch"),TEXT("Roll"),TEXT("Attack"),TEXT("Parry")})
            {
                const FString Name=FString(TEXT("IA_"))+Key;
                Actions.Add(Key,LoadObject<UInputAction>(nullptr,*(TEXT("/Game/ProjectMorden/Input/Actions/")+Name+TEXT(".")+Name)));
            }
            if (bFocusTest) { BuildFocusTest(); }
            else { Build(); }
            Started=FPlatformTime::Seconds();
        }
        RecordPerformance();
        const bool bCaptureFinished = CaptureScreens();
        if(Failed){FPlatformMisc::RequestExitWithStatus(false,1);return false;}
        if(Index>=Steps.Num())
        {
            if (!bCaptureFinished) { return true; }
            if (!CaptureDir.IsEmpty() && !bFocusTest)
            {
                const TCHAR* ExpectedScreens[] = {TEXT("StartScreen"), TEXT("Tutorial"), TEXT("BossIntro"), TEXT("FirstParry"), TEXT("Combat"), TEXT("Victory"), TEXT("Cinematic"), TEXT("Credits"), TEXT("Epilogue"), TEXT("EndScreen")};
                for (const TCHAR* Label : ExpectedScreens)
                {
                    Require(IFileManager::Get().FileExists(*FPaths::Combine(CaptureDir, FString(Label) + TEXT(".png"))), TEXT("missing screenshot"));
                }
                if (Failed) { return true; }
            }
            ReportPerformance();
            if (bFocusTest) { UE_LOG(LogTemp, Display, TEXT("PACKAGE_FOCUS PASS")); }
            else { UE_LOG(LogTemp,Display,TEXT("PACKAGE_ROUTE PASS time=%.2f player=%.0f boss=%.0f"),Clock(),HP(),BossHP()); }
            FPlatformMisc::RequestExitWithStatus(false,0);
            return false;
        }
        FStep& Step=Steps[Index];
        if(Elapsed()>Step.Timeout)
        {
            UE_LOG(LogTemp,Error,TEXT("PACKAGE_ROUTE FAIL timeout %s"),*Step.Label);
            Require(false,TEXT("timeout"));return true;
        }
        if(Step.Tick() && !Failed)
        {
            UE_LOG(LogTemp,Display,TEXT("PACKAGE_ROUTE %.2f %s"),Clock(),*Step.Label);
            ++Index;Started=FPlatformTime::Seconds();
        }
        return true;
    }
};

static FAutoConsoleCommand StartPackageRoute(TEXT("Morden.PackageTest"),TEXT("Run packaged input regression"),FConsoleCommandDelegate::CreateLambda([]
{
    const TSharedRef<FPackageRoute> Route=MakeShared<FPackageRoute>();
    if (FParse::Value(FCommandLine::Get(), TEXT("MordenCaptureDir="), Route->CaptureDir))
    {
        IFileManager::Get().MakeDirectory(*Route->CaptureDir, true);
    }
    Route->bFocusTest = FParse::Param(FCommandLine::Get(), TEXT("MordenFocusTest"));
    FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Route](float Delta){return Route->Tick(Delta);}));
}));
}
#endif

