#include "MordenTutorialGuide.h"
#include "Blueprint/WidgetTree.h"
#include "Components/BoxComponent.h"
#include "Components/TextBlock.h"
#include "Components/Border.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Project_MordenCharacter.h"
#include "Project_MordenGameMode.h"

TSharedRef<SWidget> UMordenTutorialGuide::RebuildWidget()
{
	if (WidgetTree && !WidgetTree->RootWidget)
	{
		//[안내 배치] 체력바와 겹치지 않게 화면 하단 중앙에 한 줄만 표시한다.
		auto* Root = WidgetTree->ConstructWidget<UOverlay>();
		WidgetTree->RootWidget = Root;
		auto* Panel = WidgetTree->ConstructWidget<UBorder>();
		Panel->SetBrushColor(FLinearColor(0.012f, 0.017f, 0.023f, 0.86f));
		Panel->SetPadding(FMargin(24.f, 12.f));
		auto* Layout = Root->AddChildToOverlay(Panel);
		Layout->SetHorizontalAlignment(HAlign_Center);
		Layout->SetVerticalAlignment(VAlign_Bottom);
		Layout->SetPadding(FMargin(0.f, 0.f, 0.f, 96.f));
		Hint = WidgetTree->ConstructWidget<UTextBlock>();
		auto Font = Hint->GetFont();
		Font.Size = 23;
		Hint->SetFont(Font);
		Hint->SetColorAndOpacity(FSlateColor(FLinearColor(1.f, 0.89f, 0.68f)));
		Panel->SetContent(Hint);
	}
	return Super::RebuildWidget();
}

void UMordenTutorialGuide::ShowLesson(EMordenLesson Lesson)
{
	static const TCHAR* Instructions[] = {
		TEXT("W A S D   이동     ·     마우스   시점 조절"),
		TEXT("Space   점프해서 기둥을 넘으세요"),
		TEXT("C   누른 채로 낮은 통로를 지나세요"),
		TEXT("왼쪽 Shift   구르기로 낙석을 피하세요"),
		TEXT("마우스 왼쪽 버튼   넝쿨을 두 번 베세요"),
		TEXT("정문으로 들어가세요")
	};
	const int32 Index = static_cast<int32>(Lesson);
	if (Hint && Index < UE_ARRAY_COUNT(Instructions))
	{
		Hint->SetText(FText::FromString(Instructions[Index]));
	}
}

AMordenTutorialCheckpoint::AMordenTutorialCheckpoint()
{
	auto* Box = CreateDefaultSubobject<UBoxComponent>(TEXT("Passage"));
	SetRootComponent(Box);
	Box->InitBoxExtent(FVector(20.f, 225.f, 160.f));
	Box->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Box->SetCollisionResponseToAllChannels(ECR_Ignore);
	Box->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	Box->SetGenerateOverlapEvents(true);
}

void AMordenTutorialCheckpoint::NotifyActorBeginOverlap(AActor* OtherActor)
{
	Super::NotifyActorBeginOverlap(OtherActor);
	auto* Player = Cast<AProject_MordenCharacter>(OtherActor);
	if (!IsValid(Player) || !Player->IsPlayerControlled() || Lesson >= EMordenLesson::Attack)
	{
		return;
	}
	//[앉기 출구] 실제로 몸을 낮춘 상태로 통과했는지 확인한다.
	if (Lesson == EMordenLesson::Crouch && !Player->bIsCrouched)
	{
		return;
	}
	if (auto* Mode = GetWorld()->GetAuthGameMode<AProject_MordenGameMode>())
	{
		Mode->CompleteLesson(Lesson);
	}
}
