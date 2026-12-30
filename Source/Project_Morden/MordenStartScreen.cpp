#include "MordenStartScreen.h"
#include "MordenPresentation.h"
#include "Components/WidgetSwitcher.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/SizeBox.h"
#include "Components/Spacer.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Kismet/GameplayStatics.h"
#include "Project_MordenGameMode.h"

TSharedRef<SWidget> UMordenStartScreen::RebuildWidget()
{
	//[화면 중복 구성 방지] 처음 표시할 때만 위젯 트리를 만든다.
	if (WidgetTree && !WidgetTree->RootWidget)
	{
		UOverlay* Root = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("StartScreenRoot"));
		WidgetTree->RootWidget = Root;

		//[시작 화면 배경] 전체 화면을 어둡게 덮어 게임 화면과 구분한다.
		UBorder* Background = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Background"));
		Background->SetBrushColor(FLinearColor(0.018f, 0.023f, 0.03f, 1.f));
		UOverlaySlot* BackgroundSlot = Root->AddChildToOverlay(Background);
		BackgroundSlot->SetHorizontalAlignment(HAlign_Fill);
		BackgroundSlot->SetVerticalAlignment(VAlign_Fill);

		//[시작 화면 배치] 제목과 버튼을 화면 중앙에 배치한다.
		UVerticalBox* Content = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("Content"));
		UOverlaySlot* ContentSlot = Root->AddChildToOverlay(Content);
		ContentSlot->SetHorizontalAlignment(HAlign_Center);
		ContentSlot->SetVerticalAlignment(VAlign_Center);
		ContentSlot->SetPadding(FMargin(32.f));

		UTextBlock* Title = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("Title"));
		Title->SetText(FText::FromString(TEXT("박성철 vs Morden")));
		FSlateFontInfo TitleFont = Title->GetFont();
		TitleFont.Size = 42;
		Title->SetFont(TitleFont);
		Title->SetColorAndOpacity(FSlateColor(FLinearColor(0.92f, 0.86f, 0.72f, 1.f)));
		Title->SetJustification(ETextJustify::Center);
		Content->AddChildToVerticalBox(Title)->SetHorizontalAlignment(HAlign_Center);

		USpacer* Gap = WidgetTree->ConstructWidget<USpacer>(USpacer::StaticClass(), TEXT("TitleGap"));
		Gap->SetSize(FVector2D(1.f, 40.f));
		Content->AddChildToVerticalBox(Gap);

		//[시작 버튼 크기] 화면 비율이 달라도 버튼 크기와 중앙 정렬을 유지한다.
		USizeBox* ButtonBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("ButtonBox"));
		ButtonBox->SetWidthOverride(360.f);
		ButtonBox->SetHeightOverride(64.f);
		Content->AddChildToVerticalBox(ButtonBox)->SetHorizontalAlignment(HAlign_Center);
		StartButton = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("StartButton"));
		StartButton->SetBackgroundColor(FLinearColor(0.75f, 0.63f, 0.4f, 1.f));
		ButtonBox->AddChild(StartButton);

		UTextBlock* ButtonText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("StartLabel"));
		ButtonText->SetText(FText::FromString(TEXT("게임 시작")));
		FSlateFontInfo ButtonFont = ButtonText->GetFont();
		ButtonFont.Size = 24;
		ButtonText->SetFont(ButtonFont);
		ButtonText->SetColorAndOpacity(FSlateColor(FLinearColor(0.04f, 0.04f, 0.04f, 1.f)));
		StartButton->AddChild(ButtonText);

		//[타이틀 연결] 새 화면을 불러오지 못하면 기존 시작 버튼을 사용한다.
		if (GetWorld()->GetMapName().EndsWith(TEXT("L_Morden_Main")))
		{
			TitleArt = UMordenPresentation::Create(GetOwningPlayer(), TEXT("Title"));
			if (TitleArt)
			{
				Content->SetVisibility(ESlateVisibility::Collapsed);
				SetVisibility(ESlateVisibility::Visible);
				auto* Layer = Root->AddChildToOverlay(TitleArt);
				Layer->SetHorizontalAlignment(HAlign_Fill);
				Layer->SetVerticalAlignment(VAlign_Fill);
				TitleArt->SetVisibility(ESlateVisibility::HitTestInvisible);
				RefreshMenu();
			}
		}
	}

	return Super::RebuildWidget();
}

void UMordenStartScreen::NativeConstruct()
{
	Super::NativeConstruct();

	//[클릭 중복 방지] 재구성되어도 같은 함수를 한 번만 연결한다.
	if (IsValid(StartButton))
	{
		StartButton->OnClicked.AddUniqueDynamic(this, &UMordenStartScreen::HandleStartClicked);
	}
}

void UMordenStartScreen::NativeDestruct()
{
	//[클릭 연결 해제] 제거한 화면에 남은 버튼 요청을 정리한다.
	if (IsValid(StartButton))
	{
		StartButton->OnClicked.RemoveDynamic(this, &UMordenStartScreen::HandleStartClicked);
	}

	Super::NativeDestruct();
}

void UMordenStartScreen::FocusStartButton()
{
	if (IsValid(StartButton) && IsValid(GetOwningPlayer()))
	{
		if (TitleArt) { SetUserFocus(GetOwningPlayer()); }
		else { StartButton->SetUserFocus(GetOwningPlayer()); }
	}
}

namespace
{
const FName Items[] = {TEXT("Item_Start"), TEXT("Item_Credits"), TEXT("Item_Quit"), TEXT("Item_ConfirmYes"), TEXT("Item_ConfirmNo")};
}

void UMordenStartScreen::RefreshMenu()
{
	if (!TitleArt) { return; }
	for (int32 Index = 0; Index < 5; ++Index)
	{
		if (auto* Item = Cast<UWidgetSwitcher>(TitleArt->GetWidgetFromName(Items[Index])))
		{
			Item->SetActiveWidgetIndex(Index == Choice ? 1 : 0);
		}
	}
	if (auto* Menu = TitleArt->GetWidgetFromName(TEXT("Menu"))) { Menu->SetVisibility(bConfirm ? ESlateVisibility::Hidden : ESlateVisibility::HitTestInvisible); }
	if (auto* Confirm = TitleArt->GetWidgetFromName(TEXT("Confirm"))) { Confirm->SetVisibility(bConfirm ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden); }
}

void UMordenStartScreen::ReturnToTitle()
{
	if (CreditsArt)
	{
		CreditsArt->RemoveFromParent();
		CreditsArt = nullptr;
		if (auto* Mode = Cast<AProject_MordenGameMode>(UGameplayStatics::GetGameMode(this))) { Mode->SetTitleCreditsMusic(false); }
	}
	Choice = 0;
	bConfirm = false;
	SkipUntil = -1.f;
	RefreshMenu();
}

void UMordenStartScreen::Choose()
{
	if (LoadingArt) { return; }
	if (CreditsArt)
	{
		if (Elapsed <= SkipUntil) { ReturnToTitle(); }
		else { SkipUntil = Elapsed + 3.f; }
		return;
	}
	if (Choice == 2) { bConfirm = true; Choice = 4; RefreshMenu(); return; }
	if (Choice == 3) { UKismetSystemLibrary::QuitGame(this, GetOwningPlayer(), EQuitPreference::Quit, false); return; }
	if (Choice == 4) { ReturnToTitle(); return; }
	const bool Credits = Choice == 1;
	auto* Page = UMordenPresentation::Create(GetOwningPlayer(), Credits ? TEXT("Credits") : TEXT("Loading"));
	if (!Page)
	{
		if (!Credits) { HandleStartClicked(); }
		return;
	}
	if (Credits)
	{
		CreditsArt = Page;
		if (auto* Mode = Cast<AProject_MordenGameMode>(UGameplayStatics::GetGameMode(this))) { Mode->SetTitleCreditsMusic(true); }
	}
	else { LoadingArt = Page; }
	Page->SetVisibility(ESlateVisibility::HitTestInvisible);
	Page->AddToViewport(101);
	Elapsed = 0.f;
}

void UMordenStartScreen::NativeTick(const FGeometry& Geometry, float Delta)
{
	Super::NativeTick(Geometry, Delta);
	Elapsed += Delta;
	if (LoadingArt && Elapsed >= 0.35f)
	{
		LoadingArt->RemoveFromParent();
		LoadingArt = nullptr;
		HandleStartClicked();
		return;
	}
	if (CreditsArt)
	{
		if (auto* Roll = CreditsArt->GetWidgetFromName(TEXT("Roll"))) { Roll->SetRenderTranslation(FVector2D(0, FMath::Lerp(1080.f, -2370.f, FMath::Min(1.f, Elapsed / 60.f)))); }
		if (auto* Skip = CreditsArt->GetWidgetFromName(TEXT("Skip"))) { Skip->SetRenderOpacity(Elapsed < SkipUntil ? 1.f : 0.f); }
		if (auto* Fade = CreditsArt->GetWidgetFromName(TEXT("EndBlack"))) { Fade->SetRenderOpacity(FMath::Clamp(Elapsed - 63.f, 0.f, 1.f)); }
		if (Elapsed >= 64.f) { ReturnToTitle(); }
	}
}

FReply UMordenStartScreen::NativeOnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event)
{
	if (!TitleArt) { return Super::NativeOnKeyDown(Geometry, Event); }
	if (Event.IsRepeat() || LoadingArt) { return FReply::Handled(); }
	const FKey Key = Event.GetKey();
	if (CreditsArt || Key == EKeys::Enter || Key == EKeys::SpaceBar || Key == EKeys::Gamepad_FaceButton_Bottom) { Choose(); }
	else if (Key == EKeys::Escape || Key == EKeys::Gamepad_FaceButton_Right) { ReturnToTitle(); }
	else
	{
		const bool Prev = Key == EKeys::Up || Key == EKeys::Left || Key == EKeys::W || Key == EKeys::Gamepad_DPad_Up;
		const bool Next = Key == EKeys::Down || Key == EKeys::Right || Key == EKeys::S || Key == EKeys::Gamepad_DPad_Down;
		if (Prev || Next)
		{
			Choice = bConfirm ? 7 - Choice : (Choice + (Prev ? 2 : 1)) % 3;
			RefreshMenu();
		}
	}
	return FReply::Handled();
}

int32 UMordenStartScreen::Hover(const FPointerEvent& Event) const
{
	if (TitleArt && !CreditsArt && !LoadingArt)
	{
		for (int32 Index = bConfirm ? 3 : 0; Index < (bConfirm ? 5 : 3); ++Index)
		{
			auto* Item = TitleArt->GetWidgetFromName(Items[Index]);
			if (Item && Item->GetCachedGeometry().IsUnderLocation(Event.GetScreenSpacePosition())) { return Index; }
		}
	}
	return INDEX_NONE;
}

FReply UMordenStartScreen::NativeOnMouseMove(const FGeometry& Geometry, const FPointerEvent& Event)
{
	const int32 Index = Hover(Event);
	if (Index >= 0 && Index != Choice && !Event.GetCursorDelta().IsNearlyZero()) { Choice = Index; RefreshMenu(); }
	return Super::NativeOnMouseMove(Geometry, Event);
}

FReply UMordenStartScreen::NativeOnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event)
{
	if (!TitleArt) { return Super::NativeOnMouseButtonDown(Geometry, Event); }
	if (Event.GetEffectingButton() == EKeys::LeftMouseButton)
	{
		const int32 Index = Hover(Event);
		if (Index >= 0) { Choice = Index; }
		if (Index >= 0 || CreditsArt) { Choose(); }
	}
	return FReply::Handled();
}

void UMordenStartScreen::HandleStartClicked()
{
	//[게임모드 시작 요청] 단계 확인과 조작 복구는 게임모드가 처리한다.
	AProject_MordenGameMode* GameMode = Cast<AProject_MordenGameMode>(UGameplayStatics::GetGameMode(this));
	if (IsValid(GameMode))
	{
		GameMode->StartTutorial();
	}
}
