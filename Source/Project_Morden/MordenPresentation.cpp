#include "MordenPresentation.h"
#include "Components/WidgetSwitcher.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/SizeBox.h"
#include "GameFramework/PlayerController.h"
#include "TimerManager.h"

UUserWidget* UMordenPresentation::Create(APlayerController* PC, const FString& Name)
{
    const FString Path = TEXT("/Game/ProjectMorden/YOONG/_Test/UI_20261225_v13/Widgets/WBP_") + Name + TEXT(".WBP_") + Name + TEXT("_C");
    UClass* Class = LoadClass<UUserWidget>(nullptr, *Path);
    return PC && Class ? CreateWidget<UUserWidget>(PC, Class) : nullptr;
}

void UMordenPresentation::Start(APlayerController* PC)
{
    Controller = PC;
    Bar = Create(PC, TEXT("PlayerHealth"));
    Guide = Create(PC, TEXT("KeyGuide"));
    for (UUserWidget* Widget : {Bar.Get(), Guide.Get()})
    {
        if (Widget)
        {
            Widget->SetVisibility(ESlateVisibility::Collapsed);
            Widget->AddToViewport(15);
        }
    }
}

void UMordenPresentation::Update(float Health, int32 Lesson, bool bVisible)
{
    if (!Controller.IsValid()) { return; }
    const float Now = Controller->GetWorld()->GetTimeSeconds();
    if (Guide)
    {
        Guide->SetVisibility(bVisible && Lesson >= 0 ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
        if (auto* Index = Cast<UWidgetSwitcher>(Guide->GetWidgetFromName(TEXT("Switcher"))); Index && Lesson >= 0)
        {
            Index->SetActiveWidgetIndex(Lesson);
        }
    }
    if (!Bar) { return; }
    Bar->SetVisibility(bVisible ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
    if (!bVisible) { return; }
    if (Health != LastHealth)
    {
        ChangedAt = Now;
        LagHealth = LastHealth;
        LastHealth = Health;
    }
    const float Lag = FMath::Lerp(LagHealth, Health, FMath::Clamp((Now - ChangedAt - 0.5f) / 0.4f, 0.f, 1.f));
    auto Width = [this](FName Name, float Ratio)
    {
        if (auto* Part = Bar->GetWidgetFromName(Name))
        {
            if (auto* Box = Cast<USizeBox>(Part)) { Box->SetWidthOverride(492.f * Ratio); }
            else if (auto* Canvas = Cast<UCanvasPanelSlot>(Part->Slot))
            {
                Canvas->SetSize(FVector2D(492.f * Ratio, Canvas->GetSize().Y));
            }
        }
    };
    Width(TEXT("FillClip"), Health);
    Width(TEXT("LagClip"), Lag);
    for (FString Name : {TEXT("Fill"), TEXT("Lines"), TEXT("FillLow"), TEXT("LinesLow")})
    {
        if (auto* Part = Bar->GetWidgetFromName(*Name))
        {
            Part->SetVisibility(Name.EndsWith(TEXT("Low")) == (Health <= 0.25f)
                ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden);
        }
    }
}

void UMordenPresentation::Banner(const FString& Name, float Seconds)
{
    if (!Controller.IsValid()) { return; }
    if (Notice) { Notice->RemoveFromParent(); }
    Notice = Create(Controller.Get(), Name);
    if (!Notice) { return; }
    Notice->SetVisibility(ESlateVisibility::HitTestInvisible);
    Notice->AddToViewport(30);
    for (FName Id : {FName("Plate"), FName("Banner"), FName("Dim")})
    {
        if (auto* Part = Notice->GetWidgetFromName(Id)) { Part->SetRenderOpacity(1.f); }
    }
    auto& Timers = Controller->GetWorldTimerManager();
    const double StartTime = Controller->GetWorld()->GetTimeSeconds();
    Timers.SetTimer(NoticeTimer, FTimerDelegate::CreateWeakLambda(this, [this, StartTime, Seconds, Name]()
    {
        if (!Controller.IsValid() || !Notice) { return; }
        const float T = Controller->GetWorld()->GetTimeSeconds() - StartTime;
        if (T >= Seconds)
        {
            Controller->GetWorldTimerManager().ClearTimer(NoticeTimer);
            Notice->RemoveFromParent();
            Notice = nullptr;
            return;
        }
        const bool Boss = Name == TEXT("BossName");
        if (auto* Part = Notice->GetWidgetFromName(Boss ? TEXT("Plate") : TEXT("Banner")))
        {
            const float In = Boss ? T / 0.5f : (Name == TEXT("Victory") ? T - 0.4f : (T - 0.6f) / 0.8f);
            Part->SetRenderOpacity(FMath::Clamp(FMath::Min(In, (Seconds - T) / (Name == TEXT("Victory") ? 1.f : 0.5f)), 0.f, 1.f));
        }
        if (auto* Dim = Notice->GetWidgetFromName(TEXT("Dim"))) { Dim->SetRenderOpacity(FMath::Min(1.f, T / 0.6f)); }
    }), 0.033f, true);
}

void UMordenPresentation::Close()
{
    if (Controller.IsValid()) { Controller->GetWorldTimerManager().ClearTimer(NoticeTimer); }
    for (UUserWidget* Widget : {Bar.Get(), Guide.Get(), Notice.Get()})
    {
        if (Widget) { Widget->RemoveFromParent(); }
    }
}
