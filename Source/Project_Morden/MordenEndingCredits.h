#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "MordenEndingCredits.generated.h"

//[엔딩 크레딧] 전달 위젯에 스크롤과 두 번 입력하여 건너뛰는 기능을 연결한다.
UCLASS()
class UMordenEndingCredits : public UUserWidget
{
	GENERATED_BODY()

public:
	bool Prepare();

	//[건너뛰기 입력] 화면 입력과 동일한 확인 절차를 제공한다.
	UFUNCTION(BlueprintCallable, Category="Game Flow|UI")
	void RequestSkip();

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeTick(const FGeometry& Geometry, float Delta) override;
	virtual FReply NativeOnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event) override;

private:
	UPROPERTY(Transient)
	TObjectPtr<UUserWidget> CreditsArt;

	double StartedAt = 0.0;
	double SkipUntil = -1.0;
};
