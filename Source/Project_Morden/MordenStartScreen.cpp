#include "MordenStartScreen.h"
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
		StartButton->SetUserFocus(GetOwningPlayer());
	}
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
