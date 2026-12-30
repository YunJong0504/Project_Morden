// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "TimerManager.h"
#include "Components/SlateWrapperTypes.h"
#include "MordenTutorialGuide.h"
#include "Project_MordenGameMode.generated.h"

class UUserWidget;
class ULevelSequence;
class ULevelSequencePlayer;
class ALevelSequenceActor;
class UMovieSceneSequencePlayer;
class ACharacter;
class UAudioComponent;
class USoundBase;
class UMordenEndingCredits;
class UExponentialHeightFogComponent;
class UDirectionalLightComponent;
class UNiagaraComponent;

//[진행 상태] 게임 흐름을 구분하는 상태 목록. 전환 기능은 이후에 구현한다.
UENUM(BlueprintType)
enum class EMordenGamePhase : uint8
{
	StartScreen, // 게임 시작 전 화면
	Tutorial,    // 폐성터 조작 튜토리얼
	FirstParry,  // 첫 패링 구간
	Combat,      // 보스 전투
	RetryScreen, // 첫 패링 실패.전투 사망 후 재도전 화면
	Ending,      // 보스 처치.검 탈취.엔딩 연출
	EndScreen,   // 게임 완료 후 종료 화면
	BossIntro    // 입구 봉쇄 후 보스 등장 연출
};

//[엔딩 세부 단계] 최종 연출과 화면의 순서를 구분한다.
UENUM(BlueprintType)
enum class EMordenEndingStage : uint8
{
	Inactive,
	Victory,
	Cinematic,
	Credits,
	Epilogue
};
/** Simple GameMode for a third person game */
UCLASS(abstract)
class AProject_MordenGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	
	UPROPERTY(Transient)
	TObjectPtr<class UMordenPresentation> Presentation;
	FTimerHandle PresentationTimer;
	void UpdatePresentation();

	/** Constructor */
	AProject_MordenGameMode();

	//[시작 지점 선택] 우리 맵의 전용 시작 지점을 우선 사용한다.
	virtual AActor* ChoosePlayerStart_Implementation(AController* Player) override;

	//[진행 상태 조회] 현재 게임 단계를 반환한다. 상태는 변경하지 않는다.
	UFUNCTION(BlueprintPure, Category="Game Flow")
	EMordenGamePhase GetCurrentPhase() const;

	//[진행 상태 변경] 전달받은 단계로 현재 상태를 변경한다. 화면 전환은 아직 처리하지 않는다.
	UFUNCTION(BlueprintCallable, Category="Game Flow")
	void SetCurrentPhase(EMordenGamePhase NewPhase);

	//[현재 맵 재시작] 맵을 다시 불러와 플레이 상태를 초기화한다.
	UFUNCTION(BlueprintCallable, Category="Game Flow")
	void RestartCurrentLevel();

	//[게임 시작] 시작 화면을 제거하고 튜토리얼 조작을 활성화한다.
	UFUNCTION(BlueprintCallable, Category = "Game Flow")
	void StartTutorial();

	//[타이틀 음악] 크레딧에서 타이틀로 돌아올 때의 음원을 교체한다.
	UFUNCTION(BlueprintCallable, Category="Game Flow|Audio")
	void SetTitleCreditsMusic(bool bCredits);

	//[플레이어 사망 처리] 사망 연출 후 재도전 화면으로 전환을 준비한다.
	UFUNCTION(BlueprintCallable, Category="Game Flow")
	void HandlePlayerDeath();

	//[첫 패링 성공] 첫 패링을 통과하면 일반 전투 단계로 전환한다.
	void HandleFirstParrySuccess();

	//[첫 패링 실패] 실패하면 재도전 화면 전환을 시작한다.
	void HandleFirstParryFailure();

	//[보스 처치 처리] 보스를 처치하면 엔딩 단계로 전환한다.
	void HandleBossDefeated();

	//[엔딩 완료] 엔딩이 끝나면 종료 화면을 표시한다.
	UFUNCTION(BlueprintCallable, Category="Game Flow")
	void HandleEndingFinished();

	//[크레딧 건너뛰기] 두 번 입력한 경우에도 후일담은 재생한다.
	void SkipEndingCredits();

	//[보스 등장] 입구 봉쇄 직후에만 연출을 시작한다.
	void StartBossIntro();

	void CompleteLesson(EMordenLesson Completed);
	void RecordTutorialCrouch();
	void RecordTutorialRoll();
	bool CanEnterArena() const { return !bGuidedTutorial || CurrentLesson == EMordenLesson::Gate; }

protected:
	UPROPERTY(Transient, BlueprintReadOnly, Category="Tutorial")
	TObjectPtr<UMordenTutorialGuide> TutorialGuide;

	UPROPERTY(BlueprintReadOnly, Category="Tutorial")
	EMordenLesson CurrentLesson = EMordenLesson::Move;

	bool bGuidedTutorial = false;
	bool bVineCleared = false;
	bool bCrouchedDuringLesson = false;
	bool bRolledDuringLesson = false;
	bool bReachedRollExit = false;

	//[첫 만남 시퀀스] 메인 맵 입장 시 재생하는 실제 컷씬.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Game Flow|Cinematics")
	TSoftObjectPtr<ULevelSequence> BossIntroSequence;

	//[연습 맵 연출 길이] 0초이면 즉시 첫 패링으로 진행한다.
	UPROPERTY(EditDefaultsOnly, Category="Game Flow", meta=(ClampMin="0.0"))
	float BossIntroDuration = 2.f;

	//[연습 맵 엔딩] 실제 컷씬이 없는 연습 맵의 암전 시간.
	UPROPERTY(EditDefaultsOnly, Category="Game Flow", meta=(ClampMin="0.0"))
	float EndingFadeDuration = 2.f;

	FTimerHandle EndingTimer;

	//[단계별 음악] 한 곡만 활성화하고 전환용 페이드 음원을 정리한다.
	UPROPERTY(Transient, BlueprintReadOnly, Category="Game Flow|Audio")
	TObjectPtr<UAudioComponent> BackgroundMusic;
	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> FadingMusic;
	FTimerHandle VictoryMusicTimer;
	FTimerHandle VictoryFadeTimer;
	void PlayBackgroundMusic(USoundBase* Sound, float FadeSeconds = 0.3f);
	void StopBackgroundMusic(float FadeSeconds = 0.f);
	void PlayVictoryMusic();
	void FadeVictoryMusic();

	//[아레나 조명] 첫 패링 성공 뒤 안개와 해를 전투 값으로 전환하고 엔딩 전 복구한다.
	TWeakObjectPtr<UExponentialHeightFogComponent> ArenaFog;
	TWeakObjectPtr<UDirectionalLightComponent> ArenaSun;
	UPROPERTY(Transient)
	TObjectPtr<UNiagaraComponent> ArenaFogLift;
	FTimerHandle ArenaAtmosphereTimer;
	float ArenaFogBeforeCombat = 0.f;
	float ArenaSunBeforeCombat = 0.f;
	float ArenaAtmosphereStartedAt = 0.f;
	void StartArenaCombatAtmosphere();
	void UpdateArenaCombatAtmosphere();
	void RestoreArenaAtmosphere();
	//[최종 엔딩] 실제 레벨 시퀀스와 전달 음향을 순서대로 재생한다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Game Flow|Cinematics")
	TSoftObjectPtr<ULevelSequence> EndingSequence;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Game Flow|Cinematics")
	TSoftObjectPtr<ULevelSequence> EpilogueSequence;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Game Flow|Cinematics")
	TSoftObjectPtr<USoundBase> CreditsMusic;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Game Flow|Cinematics")
	TSoftObjectPtr<USoundBase> EpilogueSound;
	UPROPERTY(Transient, BlueprintReadOnly, Category="Game Flow|Cinematics")
	EMordenEndingStage EndingStage = EMordenEndingStage::Inactive;
	UPROPERTY(Transient, BlueprintReadOnly, Category="Game Flow|Cinematics")
	TObjectPtr<ULevelSequencePlayer> EndingSequencePlayer;
	UPROPERTY(Transient, BlueprintReadOnly, Category="Game Flow|Cinematics")
	TObjectPtr<ALevelSequenceActor> EndingSequenceActor;
	UPROPERTY(Transient, BlueprintReadOnly, Category="Game Flow|Cinematics")
	TObjectPtr<UMordenEndingCredits> EndingCreditsWidget;
	UPROPERTY(Transient, BlueprintReadOnly, Category="Game Flow|Cinematics")
	TObjectPtr<UAudioComponent> EndingAudio;
	TWeakObjectPtr<AActor> EndingPreviousView;
	bool bEndingInputLocked = false;
	bool bEndingAdvanceQueued = false;
	void BeginEndingCinematic();
	bool PlayEndingSequence(const TSoftObjectPtr<ULevelSequence>& Asset);
	UFUNCTION()
	void QueueEndingAdvance();
	void AdvanceEnding();
	void BeginEndingCredits();
	void BeginEndingEpilogue();
	void ClearEndingSequence();
	void ClearEndingAudio();
	void ClearEnding(bool bKeepLocked);
	FTimerHandle BossIntroTimer;
	FTimerHandle IntroCameraCleanupTimer;
	TWeakObjectPtr<class ACameraActor> IntroCamera;
	TWeakObjectPtr<AActor> IntroPreviousView;
	ESlateVisibility IntroHUDVisibility = ESlateVisibility::Visible;

	UPROPERTY(Transient)
	TObjectPtr<ULevelSequencePlayer> IntroSequencePlayer;
	UPROPERTY(Transient)
	TObjectPtr<ALevelSequenceActor> IntroSequenceActor;

	struct FIntroCharacterState
	{
		TWeakObjectPtr<ACharacter> Character;
		bool bHidden = false;
		bool bCollision = true;
		uint8 MovementMode = 0;
		uint8 CustomMovementMode = 0;

		void CaptureAndFreeze(ACharacter* InCharacter, bool bHide = true);
		void Restore();
	};
	FIntroCharacterState EndingPlayerState;
	FIntroCharacterState EndingBossState;
	FIntroCharacterState IntroPlayerState;
	FIntroCharacterState IntroBossState;
	bool bBossIntroPlayed = false;
	bool bIntroViewCaptured = false;
	bool bIntroCompleted = false;
	FVector IntroViewLocation = FVector::ZeroVector;
	FRotator IntroViewRotation = FRotator::ZeroRotator;
	float IntroViewFOV = 76.7f;
	double IntroDuration = 0.0;

	bool PlayBossIntroSequence();
	void CaptureBossIntroView(const UMovieSceneSequencePlayer& SequencePlayer, FFrameTime Current, FFrameTime Previous);
	UFUNCTION()
	void HandleBossIntroSequenceFinished();
	UFUNCTION()
	void HandleBossIntroSequenceStopped();
	void FinishBossIntro();
	void ClearBossIntro(bool bBlendToPlayer = false);
	void DestroyIntroCamera();
	void SetFirstParryCamera();

	//[게임 시작] 맵에 맞느 초기 진행 단계를 준비한다.
	virtual void BeginPlay() override;

	//[플레이 종료] 슬로모션과 남아 있는 전환 예약을 정리한다.
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	//[게임 안내 화면 생성] HUD를 생성해 화면에 한 번만 표시한다.
	void CreateGameHUD();

	//[시작 화면 표시] 게임 조작을 차단하고 게임 시작 버튼을 표시한다.
	void ShowStartScreen();

	//[시작 화면 종류] 게임 시작 시 사용할 위젯 클래스를 지정한다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Game Flow|UI")
	TSubclassOf<UUserWidget> StartScreenWidgetClass;

	//[생성된 시작 화면] 표시 중인 화면을 보관하고 중복 생성을 막는다.
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Game Flow|UI")
	UUserWidget* StartScreenWidget = nullptr;

	//[사망 연출 대기 종료] 대기가 끝나면 재도전 화면 단계로 전환한다.
	void FinishPlayerDeathSequence();

	//[재도전 화면 표시] 화면 전환이 끝나면 재도전 단계와 UI를 활성화한다.
	void ShowRetryScreen();

	//[사망 전환 진행 여부] 사망 연출 대기가 중복으로 시작되는 것을 막는다.
	bool bIsPlayerDeathSequenceActive = false;

	//[사망 연출 타이머] 재도전 화면으로 전환하기 전 대기를 관리한다.
	FTimerHandle PlayerDeathSequenceTimerHandle;

	//[사망 동작 표시 시간] 화면을 어둡게 하기 전 사망 동작을 보여줄 시간(초).
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Game Flow|Death", meta=(ClampMin="0.01", UIMin="0.01"))
	float DeathAnimationDuration = 2.5f;

	//[사망 화면 전환 시간] 화면을 완전히 어둡게 만드는 시간(초).
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Game Flow|Death", meta=(ClampMin="0.01", UIMin="0.01"))
	float DeathFadeDuration = 0.5f;

	//[첫 패링 시간 배율] 첫 패링 구간의 진행 속도. 1이면 정상 속도다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Game Flow|FirstParry", meta = (ClampMin = "0.05", ClampMax = "1.0", UIMin = "0.05", UIMax = "1.0"))
	float FirstParryTimeDilation = 0.4f;

	//[재도전 화면 종류] 블루프린트에서 사용할 위젯 클래스를 지정한다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Game Flow|UI")
	TSubclassOf<UUserWidget> RetryScreenWidgetClass;

	//[종료 화면 종류] 엔딩 연출이 끝난 뒤 표시할 위젯을 지정한다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Game Flow|UI")
	TSubclassOf<UUserWidget> EndScreenWidgetClass;

	//[게임 안내 화면 종류] 첫 패링 안내 등을 표시할 위젯을 지정한다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Game Flow|UI")
	TSubclassOf<UUserWidget> GameHUDWidgetClass;

	//[생성된 게임 안내 화면] 표시 중인 HUD를 보관한다.
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Game Flow|UI")
	UUserWidget* GameHUDWidget = nullptr;

	//[생성된 재도전 화면] 표시 중인 위젯을 보관하고 중복 생성을 막는다.
	UPROPERTY(Transient)
	UUserWidget* RetryScreenWidget = nullptr;

	//[생성된 종료 화면] 표시 중인 위젯을 보관하고 중복 생성을 막는다.
	UPROPERTY(Transient, BlueprintReadOnly, Category="Game Flow|UI")
	UUserWidget* EndScreenWidget = nullptr;

	//[진행 상태] 현재 게임 단계. 상태 전환 기능은 이후에 구현한다.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Game Flow")
	EMordenGamePhase CurrentPhase = EMordenGamePhase::StartScreen;
};



