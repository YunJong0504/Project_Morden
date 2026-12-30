#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "MordenPresentation.generated.h"

//[전달 화면] 그림과 문구는 원본 위젯에 두고 진행 단계는 게임모드에서 전달한다.
UCLASS()
class UMordenPresentation : public UObject
{
    GENERATED_BODY()
public:
    static UUserWidget* Create(APlayerController* PC, const FString& Name);
    void Start(APlayerController* PC);
    void Update(float Health, int32 Lesson, bool bVisible);
    void Banner(const FString& Name, float Seconds);
    void Close();

private:
    UPROPERTY(Transient)
    TObjectPtr<UUserWidget> Bar;
    UPROPERTY(Transient)
    TObjectPtr<UUserWidget> Guide;
    UPROPERTY(Transient)
    TObjectPtr<UUserWidget> Notice;
    TWeakObjectPtr<APlayerController> Controller;
    FTimerHandle NoticeTimer;
    FString NoticeName;
    float NoticeDuration = 0.f;
    double NoticeStartedAt = 0.0;
    void UpdateBanner();
    int32 LastPromptLesson = -1;
    bool bNoticeSoundPlayed = false;
    float LastHealth = 1.f;
    float LagHealth = 1.f;
    float ChangedAt = 0.f;
};
