#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "GameFramework/Actor.h"
#include "MordenTutorialGuide.generated.h"

UENUM(BlueprintType)
enum class EMordenLesson : uint8
{
	Move, Jump, Crouch, Roll, Attack, Gate
};

UCLASS()
class PROJECT_MORDEN_API UMordenTutorialGuide : public UUserWidget
{
	GENERATED_BODY()
public:
	void ShowLesson(EMordenLesson Lesson);
protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	UPROPERTY(Transient)
	TObjectPtr<class UTextBlock> Hint;
};

//[통과 지점] 구간 출구에 놓고 해당 구간의 조작을 지정한다.
UCLASS()
class PROJECT_MORDEN_API AMordenTutorialCheckpoint : public AActor
{
	GENERATED_BODY()
public:
	AMordenTutorialCheckpoint();
	virtual void NotifyActorBeginOverlap(AActor* OtherActor) override;

	UPROPERTY(EditAnywhere, Category="Tutorial")
	EMordenLesson Lesson = EMordenLesson::Move;
};
