#include "MordenEndingCredits.h"
#include "MordenPresentation.h"
#include "Project_MordenGameMode.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Kismet/GameplayStatics.h"

bool UMordenEndingCredits::Prepare()
{
	CreditsArt = UMordenPresentation::Create(GetOwningPlayer(), TEXT("Credits"));
	if (!CreditsArt) { return false; }

	StartedAt = GetWorld()->GetTimeSeconds();
	SetIsFocusable(true);
	SetVisibility(ESlateVisibility::Visible);
	CreditsArt->SetVisibility(ESlateVisibility::HitTestInvisible);
	if (auto* Roll = CreditsArt->GetWidgetFromName(TEXT("Roll"))) { Roll->SetRenderTranslation(FVector2D(0, 1080.f)); }
	if (auto* Skip = CreditsArt->GetWidgetFromName(TEXT("Skip"))) { Skip->SetRenderOpacity(0.f); }
	if (auto* Fade = CreditsArt->GetWidgetFromName(TEXT("EndBlack"))) { Fade->SetRenderOpacity(0.f); }
	return true;
}

TSharedRef<SWidget> UMordenEndingCredits::RebuildWidget()
{
	if (WidgetTree && !WidgetTree->RootWidget && CreditsArt)
	{
		auto* Root = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("EndingCreditsRoot"));
		WidgetTree->RootWidget = Root;
		auto* Layer = Root->AddChildToOverlay(CreditsArt);
		Layer->SetHorizontalAlignment(HAlign_Fill);
		Layer->SetVerticalAlignment(VAlign_Fill);
	}
	return Super::RebuildWidget();
}

void UMordenEndingCredits::NativeTick(const FGeometry& Geometry, float Delta)
{
	Super::NativeTick(Geometry, Delta);
	if (!CreditsArt) { return; }
	const float Elapsed = GetWorld()->GetTimeSeconds() - StartedAt;
	if (auto* Roll = CreditsArt->GetWidgetFromName(TEXT("Roll")))
	{
		Roll->SetRenderTranslation(FVector2D(0, FMath::Lerp(1080.f, -2370.f, FMath::Clamp(Elapsed / 60.f, 0.f, 1.f))));
	}
	if (auto* Skip = CreditsArt->GetWidgetFromName(TEXT("Skip"))) { Skip->SetRenderOpacity(Elapsed < SkipUntil ? 1.f : 0.f); }
	if (auto* Fade = CreditsArt->GetWidgetFromName(TEXT("EndBlack"))) { Fade->SetRenderOpacity(FMath::Clamp(Elapsed - 63.f, 0.f, 1.f)); }
}

void UMordenEndingCredits::RequestSkip()
{
	const double Elapsed = GetWorld()->GetTimeSeconds() - StartedAt;
	if (Elapsed <= SkipUntil)
	{
		if (auto* Mode = Cast<AProject_MordenGameMode>(UGameplayStatics::GetGameMode(this))) { Mode->SkipEndingCredits(); }
	}
	else { SkipUntil = Elapsed + 3.0; }
}

FReply UMordenEndingCredits::NativeOnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event)
{
	if (!Event.IsRepeat()) { RequestSkip(); }
	return FReply::Handled();
}

FReply UMordenEndingCredits::NativeOnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event)
{
	RequestSkip();
	return FReply::Handled();
}
