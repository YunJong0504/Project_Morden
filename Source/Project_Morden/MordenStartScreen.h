#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "MordenStartScreen.generated.h"

class UButton;

UCLASS()
class PROJECT_MORDEN_API UMordenStartScreen : public UUserWidget
{
	GENERATED_BODY()

public:
	//[시작 버튼 포커스] 키보드와 마우스로 게임 시작을 선택할 수 있게 한다.
	void FocusStartButton();

protected:
	//[시작 화면 구성] 별도 미술 에셋 없이 제목과 게임 시작 버튼을 구성한다.
	virtual TSharedRef<SWidget> RebuildWidget() override;

	//[시작 버튼 연결] 화면을 표시할 때 버튼 클릭 처리를 연결한다.
	virtual void NativeConstruct() override;

	//[시작 버튼 정리] 화면을 제거할 때 클릭 연결을 해제한다.
	virtual void NativeDestruct() override;

	//[게임 시작 버튼] 표시 중인 버튼을 보관한다.
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Game Flow|UI")
	UButton* StartButton = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UUserWidget> TitleArt;
	UPROPERTY(Transient)
	TObjectPtr<UUserWidget> CreditsArt;
	UPROPERTY(Transient)
	TObjectPtr<UUserWidget> LoadingArt;
	int32 Choice = 0;
	bool bConfirm = false;
	float Elapsed = 0.f;
	float SkipUntil = -1.f;
	void RefreshMenu();
	void Choose();
	void ReturnToTitle();
	int32 Hover(const FPointerEvent& Event) const;
	virtual FReply NativeOnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event) override;
	virtual FReply NativeOnMouseMove(const FGeometry& Geometry, const FPointerEvent& Event) override;
	virtual void NativeTick(const FGeometry& Geometry, float Delta) override;

	//[게임 시작 요청] 게임모드에 튜토리얼 시작을 요청한다.
	UFUNCTION()
	void HandleStartClicked();
};
