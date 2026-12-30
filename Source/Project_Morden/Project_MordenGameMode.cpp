// Copyright Epic Games, Inc. All Rights Reserved.

#include "Project_MordenGameMode.h"
#include "Kismet/GameplayStatics.h"
#include "Project_MordenCharacter.h"
#include "GameFramework/PlayerController.h"
#include "Camera/PlayerCameraManager.h"
#include "Blueprint/UserWidget.h"
#include "GameFramework/PlayerStart.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "MordenStartScreen.h"
#include "MordenPresentation.h"
#include "MordenArenaEntrance.h"
#include "MordenBossCharacter.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "LevelSequence.h"
#include "LevelSequenceActor.h"
#include "LevelSequencePlayer.h"
#include "MordenEndingCredits.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundBase.h"
#include "MordenAudio.h"
#include "MordenCombatEffects.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/DirectionalLight.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/DirectionalLightComponent.h"

AProject_MordenGameMode::AProject_MordenGameMode()
{
	//[기본 시작 화면] 별도 위젯 에셋이 없어도 시작 화면을 사용할 수 있게 한다.
	StartScreenWidgetClass = UMordenStartScreen::StaticClass();
	BossIntroSequence = TSoftObjectPtr<ULevelSequence>(FSoftObjectPath(
		TEXT("/Game/ProjectMorden/Cinematics/Entry_20261227/LS_Entry_v23.LS_Entry_v23")));
	EndingSequence = TSoftObjectPtr<ULevelSequence>(FSoftObjectPath(
		TEXT("/Game/ProjectMorden/Cinematics/Ending_20261227/LS_Ending_v22.LS_Ending_v22")));
	EpilogueSequence = TSoftObjectPtr<ULevelSequence>(FSoftObjectPath(
		TEXT("/Game/ProjectMorden/Cinematics/Epilogue_20261226/LS_Epilogue_v01.LS_Epilogue_v01")));
	CreditsMusic = TSoftObjectPtr<USoundBase>(FSoftObjectPath(
		TEXT("/Game/ProjectMorden/Audio/Music_20261225/MUS_Credits_v06.MUS_Credits_v06")));
	EpilogueSound = TSoftObjectPtr<USoundBase>(FSoftObjectPath(
		TEXT("/Game/ProjectMorden/Audio/Temp/SW_Epilogue_SFX_v2.SW_Epilogue_SFX_v2")));
}

void AProject_MordenGameMode::PlayBackgroundMusic(USoundBase* Sound, float FadeSeconds)
{
	if (!IsValid(Sound) || !GetWorld()->GetMapName().EndsWith(TEXT("L_Morden_Main"))) { return; }
	if (IsValid(BackgroundMusic) && BackgroundMusic->Sound == Sound && BackgroundMusic->IsPlaying()) { return; }
	StopBackgroundMusic(FadeSeconds);
	BackgroundMusic = UGameplayStatics::CreateSound2D(this, Sound);
	if (BackgroundMusic)
	{
		BackgroundMusic->bIsUISound = true;
		BackgroundMusic->Play();
	}
}

void AProject_MordenGameMode::StopBackgroundMusic(float FadeSeconds)
{
	if (IsValid(FadingMusic)) { FadingMusic->Stop(); }
	FadingMusic = nullptr;
	if (IsValid(BackgroundMusic))
	{
		if (FadeSeconds > 0.f)
		{
			FadingMusic = BackgroundMusic;
			FadingMusic->FadeOut(FadeSeconds, 0.f);
		}
		else { BackgroundMusic->Stop(); }
	}
	BackgroundMusic = nullptr;
}

void AProject_MordenGameMode::SetTitleCreditsMusic(bool bCredits)
{
	if (CurrentPhase == EMordenGamePhase::StartScreen)
	{
		PlayBackgroundMusic(bCredits ? CreditsMusic.LoadSynchronous()
			: MordenAudio::Load(TEXT("Music_20261225/"), TEXT("MUS_Title_Loop_v10")));
	}
}

void AProject_MordenGameMode::PlayVictoryMusic()
{
	if (CurrentPhase != EMordenGamePhase::Ending || EndingStage != EMordenEndingStage::Victory) { return; }
	PlayBackgroundMusic(MordenAudio::Load(TEXT("Music_20261225/"), TEXT("MUS_Victory_v07")), 0.15f);
	//[승리 음악 종료] 기존 5.4초 승리 배너와 컷씬의 시작 음향이 겹치지 않도록 감쇠한다.
	GetWorldTimerManager().SetTimer(VictoryFadeTimer, this, &AProject_MordenGameMode::FadeVictoryMusic, 3.7f);
}

void AProject_MordenGameMode::FadeVictoryMusic()
{
	if (CurrentPhase == EMordenGamePhase::Ending && EndingStage == EMordenEndingStage::Victory)
	{
		StopBackgroundMusic(0.2f);
	}
}

void AProject_MordenGameMode::StartArenaCombatAtmosphere()
{
	if (!GetWorld()->GetMapName().EndsWith(TEXT("L_Morden_Main"))) { return; }
	//[아레나 조명 선택] 전달 맵의 기존 ARENA_LIGHT 태그로 튜토리얼 조명과 구분한다.
	for (TActorIterator<AExponentialHeightFog> It(GetWorld()); It; ++It)
	{
		if (It->ActorHasTag(TEXT("ARENA_LIGHT"))) { ArenaFog = It->GetComponent(); break; }
	}
	for (TActorIterator<ADirectionalLight> It(GetWorld()); It; ++It)
	{
		if (It->ActorHasTag(TEXT("ARENA_LIGHT"))) { ArenaSun = It->FindComponentByClass<UDirectionalLightComponent>(); break; }
	}
	if (ArenaFog.IsValid()) { ArenaFogBeforeCombat = ArenaFog->FogDensity; }
	if (ArenaSun.IsValid()) { ArenaSunBeforeCombat = ArenaSun->Intensity; }
	ArenaFogLift = MordenCombatEffects::At(this, TEXT("Env/FogLift/NS_Env_FogLiftStrands_v02c"), FVector::ZeroVector);
	ArenaAtmosphereStartedAt = GetWorld()->GetTimeSeconds();
	GetWorldTimerManager().SetTimer(ArenaAtmosphereTimer, this, &AProject_MordenGameMode::UpdateArenaCombatAtmosphere, 0.033f, true);
}

void AProject_MordenGameMode::UpdateArenaCombatAtmosphere()
{
	const float Alpha = FMath::Clamp(GetWorld()->GetTimeSeconds() - ArenaAtmosphereStartedAt, 0.f, 1.f);
	if (ArenaFog.IsValid()) { ArenaFog->SetFogDensity(FMath::Lerp(ArenaFogBeforeCombat, 0.020f, Alpha)); }
	if (ArenaSun.IsValid()) { ArenaSun->SetIntensity(FMath::Lerp(ArenaSunBeforeCombat, 0.5f, Alpha)); }
	if (Alpha >= 1.f) { GetWorldTimerManager().ClearTimer(ArenaAtmosphereTimer); }
}

void AProject_MordenGameMode::RestoreArenaAtmosphere()
{
	GetWorldTimerManager().ClearTimer(ArenaAtmosphereTimer);
	if (ArenaFog.IsValid()) { ArenaFog->SetFogDensity(ArenaFogBeforeCombat); }
	if (ArenaSun.IsValid()) { ArenaSun->SetIntensity(ArenaSunBeforeCombat); }
	ArenaFog.Reset();
	ArenaSun.Reset();
	MordenCombatEffects::Stop(ArenaFogLift);
}

void AProject_MordenGameMode::BeginPlay()
{
	Super::BeginPlay();

	if (GetWorld()->GetMapName().EndsWith(TEXT("L_Morden_Main")))
	{
		Presentation = NewObject<UMordenPresentation>(this);
		Presentation->Start(UGameplayStatics::GetPlayerController(this, 0));
		GetWorldTimerManager().SetTimer(PresentationTimer, this, &AProject_MordenGameMode::UpdatePresentation, 0.033f, true);
		DeathAnimationDuration = 2.9f;
		EndingFadeDuration = 5.4f;
	}

	//[튜토리얼 시작 화면] 전용 시작 지점이 있고 재도전이 아니면 시작 버튼을 기다린다.
	if (!UGameplayStatics::HasOption(OptionsString, TEXT("MordenArenaRetry")))
	{
		for (TActorIterator<APlayerStart> It(GetWorld()); It; ++It)
		{
			if (IsValid(*It) && It->PlayerStartTag == FName(TEXT("MordenTutorialStart")))
			{
				ShowStartScreen();
				return;
			}
		}
	}

	//[재도전과 연습 HUD] 시작 화면을 생략하는 경로는 바로 안내를 표시한다.
	CreateGameHUD();
	if (UGameplayStatics::HasOption(OptionsString, TEXT("MordenArenaRetry")))
	{
		if (auto* Player = UGameplayStatics::GetPlayerCharacter(this, 0)) { MordenAudio::At(this, TEXT("SFX_Temp_C3_Restart_01"), Player->GetActorLocation()); }
	}

	//[메인 맵 시작] 전용 시작 지점이 있으면 첫 패링 단계로 시작한다.
	for (TActorIterator<APlayerStart> It(GetWorld()); It; ++It)
	{
		APlayerStart* Start = *It;

		if (IsValid(Start) && Start->PlayerStartTag == FName(TEXT("MordenArenaStart")))
		{
			SetFirstParryCamera();
			SetCurrentPhase(EMordenGamePhase::FirstParry);
			return;
		}
	}

	//[연습 맵 시작] 기존 연습 맵은 바로 전투를 시험할 수 있게 한다.
	SetCurrentPhase(EMordenGamePhase::Combat);
}

void AProject_MordenGameMode::UpdatePresentation()
{
	auto* Player = Cast<AProject_MordenCharacter>(UGameplayStatics::GetPlayerCharacter(this, 0));
	if (!Presentation || !Player) { return; }
	const bool Tutorial = CurrentPhase == EMordenGamePhase::Tutorial;
	const bool Parry = CurrentPhase == EMordenGamePhase::FirstParry;
	const int32 Hint = Tutorial && CurrentLesson < EMordenLesson::Gate ? int32(CurrentLesson) : (Parry ? 5 : -1);
	Presentation->Update(Player->HealthFraction(), Hint,
		!bIsPlayerDeathSequenceActive && (Tutorial || Parry || CurrentPhase == EMordenGamePhase::Combat));
	if (TutorialGuide)
	{
		TutorialGuide->SetVisibility(Tutorial && CurrentLesson == EMordenLesson::Gate ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
}

void AProject_MordenGameMode::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorldTimerManager().ClearTimer(VictoryMusicTimer);
	GetWorldTimerManager().ClearTimer(VictoryFadeTimer);
	StopBackgroundMusic();
	RestoreArenaAtmosphere();
	ClearBossIntro();
	ClearEnding(true);
	DestroyIntroCamera();
	GetWorldTimerManager().ClearTimer(PresentationTimer);
	if (Presentation) { Presentation->Close(); }
	GetWorldTimerManager().ClearTimer(EndingTimer);
	//[시작 화면 정리] 맵을 나갈 때 이전 화면과 조작 차단 상태를 정리한다.
	if (IsValid(StartScreenWidget))
	{
		UGameplayStatics::SetGamePaused(this, false);
		StartScreenWidget->RemoveFromParent();
		StartScreenWidget = nullptr;
		if (APlayerController* Controller = UGameplayStatics::GetPlayerController(this, 0))
		{
			Controller->SetIgnoreMoveInput(false);
			Controller->SetIgnoreLookInput(false);
		}
	}

	//[종료 예약 정리] 사망·재도전 전환 예약을 제거한다.
	GetWorldTimerManager().ClearTimer(PlayerDeathSequenceTimerHandle);
	bIsPlayerDeathSequenceActive = false;

	//[종료 시간 복원] 슬로모션 상태로 플레이를 종료해도 정상 속도로 정리한다.
	UGameplayStatics::SetGlobalTimeDilation(this, 1.f);

	Super::EndPlay(EndPlayReason);
}

void AProject_MordenGameMode::ShowStartScreen()
{
	//[시작 화면 조건] 컨트롤러가 준비된 뒤 한 번만 생성한다.
	APlayerController* Controller = UGameplayStatics::GetPlayerController(this, 0);
	if (!IsValid(Controller) || IsValid(StartScreenWidget))
	{
		return;
	}

	//[시작 화면 생성] 지정이 비어 있으면 기본 시작 화면을 사용한다.
	UClass* WidgetClass = StartScreenWidgetClass ? StartScreenWidgetClass.Get() : UMordenStartScreen::StaticClass();
	StartScreenWidget = CreateWidget<UUserWidget>(Controller, WidgetClass);
	if (!IsValid(StartScreenWidget))
	{
		UE_LOG(LogTemp, Error, TEXT("시작 화면을 생성하지 못했습니다."));
		return;
	}

	SetCurrentPhase(EMordenGamePhase::StartScreen);
	StartScreenWidget->SetIsFocusable(true);
	StartScreenWidget->AddToViewport(100);

	//[게임 조작 차단] 화면 뒤에서 이동하거나 공격하지 못하게 한다.
	if (ACharacter* Player = UGameplayStatics::GetPlayerCharacter(this, 0))
	{
		Player->DisableInput(Controller);
		Player->ConsumeMovementInputVector();
		Player->StopJumping();
		Player->GetCharacterMovement()->StopMovementImmediately();
	}
	Controller->SetIgnoreMoveInput(true);
	Controller->SetIgnoreLookInput(true);
	FInputModeUIOnly InputMode;
	InputMode.SetWidgetToFocus(StartScreenWidget->TakeWidget());
	Controller->SetInputMode(InputMode);
	Controller->bShowMouseCursor = true;

	if (UMordenStartScreen* Screen = Cast<UMordenStartScreen>(StartScreenWidget))
	{
		Screen->FocusStartButton();
	}

	//[시작 대기] 시작 버튼을 누르기 전에는 낙석과 타이머 등 게임 진행도 멈춘다.
	UGameplayStatics::SetGamePaused(this, true);
	SetTitleCreditsMusic(false);
}

void AProject_MordenGameMode::StartTutorial()
{
	//[시작 중복 차단] 시작 화면에서 한 번만 튜토리얼로 전환한다.
	if (CurrentPhase != EMordenGamePhase::StartScreen || !IsValid(StartScreenWidget))
	{
		return;
	}
	APlayerController* Controller = UGameplayStatics::GetPlayerController(this, 0);
	if (!IsValid(Controller))
	{
		return;
	}

	//[시작 화면 제거] 화면과 클릭 요청을 정리한 뒤 게임 안내를 표시한다.
	UGameplayStatics::SetGamePaused(this, false);
	StopBackgroundMusic(0.3f);
	StartScreenWidget->RemoveFromParent();
	StartScreenWidget = nullptr;
	SetCurrentPhase(EMordenGamePhase::Tutorial);
	CreateGameHUD();

	//[구간 안내 시작] 통과 지점이 없는 기존 연습 맵은 바로 입장할 수 있다.
	bGuidedTutorial = UGameplayStatics::GetActorOfClass(this, AMordenTutorialCheckpoint::StaticClass()) != nullptr;
	if (bGuidedTutorial)
	{
		CurrentLesson = EMordenLesson::Move;
		bVineCleared = false;
		TutorialGuide = CreateWidget<UMordenTutorialGuide>(Controller, UMordenTutorialGuide::StaticClass());
		if (TutorialGuide)
		{
			TutorialGuide->AddToViewport(20);
			TutorialGuide->SetVisibility(ESlateVisibility::HitTestInvisible);
			TutorialGuide->ShowLesson(CurrentLesson);
		}
	}

	//[튜토리얼 조작 복구] 메뉴에서 누른 키를 비우고 게임 입력으로 전환한다.
	Controller->FlushPressedKeys();
	Controller->SetIgnoreMoveInput(false);
	Controller->SetIgnoreLookInput(false);
	if (APawn* Player = Controller->GetPawn())
	{
		Player->EnableInput(Controller);
	}
	Controller->SetInputMode(FInputModeGameOnly());
	Controller->bShowMouseCursor = false;

	//[입구 초기 겹침 복구] 시작 화면 중 입구 안에 있었다면 시작 후 한 번 처리한다.
	for (TActorIterator<AMordenArenaEntrance> It(GetWorld()); It; ++It)
	{
		It->RefreshEntranceState();
	}
}

AActor* AProject_MordenGameMode::ChoosePlayerStart_Implementation(AController* Player)
{
	//[튜토리얼 시작 지점] 첫 진입은 튜토리얼, 재도전은 기존 아레나 지점을 사용한다.
	if (!UGameplayStatics::HasOption(OptionsString, TEXT("MordenArenaRetry")))
	{
		for (TActorIterator<APlayerStart> It(GetWorld()); It; ++It)
		{
			if (IsValid(*It) && It->PlayerStartTag == FName(TEXT("MordenTutorialStart")))
			{
				return *It;
			}
		}
	}

	//[전용 시작 지점 검색] 우리 맵에 배치한 태그 지점을 우선 선택한다.
	for (TActorIterator<APlayerStart> It(GetWorld()); It; ++It)
	{
		APlayerStart* Start = *It;

		if (IsValid(Start)
			&& Start->PlayerStartTag == FName(TEXT("MordenArenaStart")))
		{
			return Start;
		}
	}

	//[기존 맵 호환] 전용 지점이 없으면 기본 선택 방식을 사용한다.
	return Super::ChoosePlayerStart_Implementation(Player);
}

EMordenGamePhase AProject_MordenGameMode::GetCurrentPhase() const
{
	//[진행 상태 조회] 저장된 현재 게임 단계를 호출한 쪽에 돌려준다.
	return CurrentPhase;
}

void AProject_MordenGameMode::SetCurrentPhase(EMordenGamePhase NewPhase)
{
	if (CurrentPhase == EMordenGamePhase::BossIntro && NewPhase != CurrentPhase)
	{
		ClearBossIntro(NewPhase == EMordenGamePhase::FirstParry && bIntroCompleted);
	}

	//[엔딩 정리] 종료 화면에서는 조작 차단을 유지하고 외부 전환에서는 복원한다.
	if (CurrentPhase == EMordenGamePhase::Ending && NewPhase != CurrentPhase)
	{
		ClearEnding(NewPhase == EMordenGamePhase::EndScreen);
	}
	//[기본 안내 종료] 보스 등장 및 재도전 화면에 조작 안내를 남기지 않는다.
	if (NewPhase != EMordenGamePhase::Tutorial && TutorialGuide)
	{
		TutorialGuide->RemoveFromParent();
		TutorialGuide = nullptr;
	}

	//[진행 상태 변경] 전달받은 새 단계를 현재 상태에 저장한다.
	CurrentPhase = NewPhase;

	//[진행 단계별 시간 배율] 첫 패링에서만 느리게 하고 나머지는 정상 속도로 복원한다.
	const float TimeDilation =
		CurrentPhase == EMordenGamePhase::FirstParry
		? FMath::Clamp(FirstParryTimeDilation, 0.05f, 1.f)
		: 1.f;

	UGameplayStatics::SetGlobalTimeDilation(this, TimeDilation);
}

void AProject_MordenGameMode::RestartCurrentLevel()
{
	//[현재 맵 확인] 에디터 플레이용 접두사를 제외한 맵 이름을 가져온다.
	const FString CurrentLevelName = UGameplayStatics::GetCurrentLevelName(this, true);

	if (CurrentLevelName.IsEmpty())
	{
		return;
	}

	//[재시작 시간 복원] 이전 구간의 슬로모션이 남지 않게 한다.
	UGameplayStatics::SetGlobalTimeDilation(this, 1.f);

	//[사망 전환 정리] 남아 있는 예약과 재도전 화면을 제거한다.
	GetWorldTimerManager().ClearTimer(PlayerDeathSequenceTimerHandle);
	bIsPlayerDeathSequenceActive = false;

	//[재시작 안내 정리] 이전 맵의 HUD가 남지 않도록 제거한다.
	if (IsValid(GameHUDWidget))
	{
		GameHUDWidget->RemoveFromParent();
		GameHUDWidget = nullptr;
	}

	if (IsValid(RetryScreenWidget))
	{
		RetryScreenWidget->RemoveFromParent();
		RetryScreenWidget = nullptr;
	}

	//[종료 화면 정리] 재시작할 때 이전 종료 화면을 제거한다.
	if (IsValid(EndScreenWidget))
	{
		EndScreenWidget->RemoveFromParent();
		EndScreenWidget = nullptr;
	}

	//[게임 조작 복원] 화면 조작을 끝내고 게임 입력으로 되돌린다.
	APlayerController* PlayerController = UGameplayStatics::GetPlayerController(this, 0);

	if (IsValid(PlayerController))
	{
		PlayerController->SetInputMode(FInputModeGameOnly());
		PlayerController->bShowMouseCursor = false;

		//[화면 페이드 복원] 재시작 전에 검은 화면 유지 상태를 해제한다.
		if (IsValid(PlayerController->PlayerCameraManager))
		{
			PlayerController->PlayerCameraManager->StopCameraFade();
		}
	}

	//[맵 재시작] 처음의 튜토리얼을 반복하지 않고 아레나의 첫 패링부터 재도전한다.
	StopBackgroundMusic();
	RestoreArenaAtmosphere();
	UGameplayStatics::OpenLevel(this, FName(*CurrentLevelName), true, TEXT("MordenArenaRetry=1"));
}

void AProject_MordenGameMode::HandlePlayerDeath()
{
	//[중복 전환 차단] 이미 사망 연출이나 재도전·엔딩 단계라면 처리하지 않는다.
	if (bIsPlayerDeathSequenceActive || CurrentPhase == EMordenGamePhase::RetryScreen || CurrentPhase == EMordenGamePhase::Ending
		|| CurrentPhase == EMordenGamePhase::EndScreen)
	{
		return;
	}

	//[실제 사망 확인] 플레이어가 사망한 경우에만 전환을 시작한다.
	AProject_MordenCharacter* Player = Cast<AProject_MordenCharacter>(UGameplayStatics::GetPlayerCharacter(this, 0));

	if (!IsValid(Player) || Player->GetCurrentActionState() != EMordenActionState::Dead)
	{
		return;
	}

	//[사망 시간 복원] 사망 연출과 재도전 대기는 정상 속도로 진행한다.
	UGameplayStatics::SetGlobalTimeDilation(this, 1.f);

	bIsPlayerDeathSequenceActive = true;
	StopBackgroundMusic(1.f);
	if (Presentation) { MordenAudio::At(this, TEXT("SFX_Temp_G2_G2_01"), Player->GetActorLocation()); }
	if (Presentation) { Presentation->Banner(TEXT("Death"), 3.4f); }

	//[사망 동작 대기] 지정 시간이 지나면 화면 페이드를 시작한다.
	GetWorldTimerManager().SetTimer(PlayerDeathSequenceTimerHandle, this, &AProject_MordenGameMode::FinishPlayerDeathSequence,
		FMath::Max(DeathAnimationDuration, 0.01f), false);
}

void AProject_MordenGameMode::FinishPlayerDeathSequence()
{
	//[진행 확인] 사망 전환 중일 때만 페이드를 시작한다.
	if (!bIsPlayerDeathSequenceActive)
	{
		return;
	}

	const float FadeDuration = FMath::Max(DeathFadeDuration, 0.01f);

	//[사망 화면 페이드] 검은 화면으로 전환하고 어두운 상태를 유지한다.
	APlayerController* PlayerController = UGameplayStatics::GetPlayerController(this, 0);

	//[화면 전환 중 입력 차단] 페이드가 시작되면 게임 조작을 받지 않는다.
	if (IsValid(PlayerController))
	{
		PlayerController->SetInputMode(FInputModeUIOnly());
		PlayerController->bShowMouseCursor = false;
	}

	if (IsValid(PlayerController) && IsValid(PlayerController->PlayerCameraManager))
	{
		PlayerController->PlayerCameraManager->StartCameraFade(
			0.f, 1.f, FadeDuration, FLinearColor::Black, false, true);
	}

	//[재도전 화면 예약] 페이드가 끝나면 재도전 화면을 표시한다.
	GetWorldTimerManager().SetTimer(PlayerDeathSequenceTimerHandle,	this, &AProject_MordenGameMode::ShowRetryScreen,
		FadeDuration, false);
}

void AProject_MordenGameMode::ShowRetryScreen()
{
	//[중복 표시 차단] 사망 전환 중일 때 한 번만 표시한다.
	if (!bIsPlayerDeathSequenceActive || IsValid(RetryScreenWidget))
	{
		return;
	}

	APlayerController* PlayerController = UGameplayStatics::GetPlayerController(this, 0);

	//[화면 준비 확인] 플레이어 컨트롤러와 지정된 위젯이 필요하다.
	if (!IsValid(PlayerController) || !RetryScreenWidgetClass)
	{
		UE_LOG(LogTemp, Warning, TEXT("재도전 화면의 컨트롤러 또는 위젯 클래스가 없습니다."));
		return;
	}

	RetryScreenWidget =	CreateWidget<UUserWidget>(PlayerController, RetryScreenWidgetClass);

	if (!IsValid(RetryScreenWidget))
	{
		return;
	}

	//[재도전 단계 전환] 생성한 화면을 표시하고 사망 대기를 종료한다.
	SetCurrentPhase(EMordenGamePhase::RetryScreen);
	bIsPlayerDeathSequenceActive = false;
	GetWorldTimerManager().ClearTimer(PlayerDeathSequenceTimerHandle);

	//[게임 안내 정리] 재도전 화면에서는 기존 HUD를 제거한다.
	if (IsValid(GameHUDWidget))
	{
		GameHUDWidget->RemoveFromParent();
		GameHUDWidget = nullptr;
	}

	RetryScreenWidget->AddToViewport(100);

	//[화면 조작] 게임 입력 대신 재도전 화면을 조작하게 한다.
	FInputModeUIOnly InputMode;
	InputMode.SetWidgetToFocus(RetryScreenWidget->TakeWidget());
	PlayerController->SetInputMode(InputMode);
	PlayerController->bShowMouseCursor = true;
}

void AProject_MordenGameMode::HandleFirstParrySuccess()
{
	//[첫 패링 단계 확인] 첫 패링 구간에서만 전투를 시작한다.
	if (CurrentPhase != EMordenGamePhase::FirstParry || bIsPlayerDeathSequenceActive)
	{
		return;
	}

	//[첫 패링 성공] 즉시 정상 속도로 돌아가 일반 패링의 히트스톱과 찌르기 입력 예약을 그대로 사용한다.
	SetCurrentPhase(EMordenGamePhase::Combat);
	StartArenaCombatAtmosphere();
	PlayBackgroundMusic(MordenAudio::Load(TEXT("Music_20261225/"), TEXT("MS_MUS_Boss_v19")));
	if (Presentation)
	{
		Presentation->Banner(TEXT("BossName"), 3.5f);
	}
}

void AProject_MordenGameMode::HandleFirstParryFailure()
{
	//[실패 중복 차단] 첫 패링 구간에서 한 번만 처리한다.
	if (CurrentPhase != EMordenGamePhase::FirstParry || bIsPlayerDeathSequenceActive)
	{
		return;
	}

	//[실패 전환 준비] 일반 전투로 넘어가지 않고 재도전 단계로 전환한다.
	bIsPlayerDeathSequenceActive = true;
	StopBackgroundMusic(0.3f);
	if (auto* Player = UGameplayStatics::GetPlayerCharacter(this, 0)) { MordenAudio::At(this, TEXT("SFX_Temp_E3_E3_01"), Player->GetActorLocation()); }
	SetCurrentPhase(EMordenGamePhase::RetryScreen);

	//[실패 화면 전환] 사망 동작 대기 없이 페이드부터 시작한다.
	FinishPlayerDeathSequence();
}

void AProject_MordenGameMode::CreateGameHUD()
{
	//[중복 생성 차단] 이미 표시 중이거나 지정한 위젯이 없으면 생성하지 않는다.
	if (IsValid(GameHUDWidget) || !GameHUDWidgetClass)
	{
		return;
	}

	APlayerController* PlayerController = UGameplayStatics::GetPlayerController(this, 0);

	if (!IsValid(PlayerController))
	{
		return;
	}

	//[안내 화면 생성] 게임 조작을 가리지 않는 HUD를 표시한다.
	GameHUDWidget = CreateWidget<UUserWidget>(PlayerController, GameHUDWidgetClass);

	if (IsValid(GameHUDWidget))
	{
		GameHUDWidget->SetVisibility(ESlateVisibility::HitTestInvisible);
		GameHUDWidget->AddToViewport(0);
		if (Presentation)
		{
			for (FName Key : {FName("PlayerHealthBar"), FName("FirstParryHint"), FName("BossNameText")})
			{
				if (auto* Old = GameHUDWidget->GetWidgetFromName(Key)) { Old->SetRenderOpacity(0.f); }
			}
		}
	}
}

void AProject_MordenGameMode::HandleBossDefeated()
{
	//[처치 전환 조건] 일반 전투 중이고 사망 전환이 진행 중이 아닐 때만 처리한다.
	if (CurrentPhase != EMordenGamePhase::Combat || bIsPlayerDeathSequenceActive)
	{
		return;
	}

	//[승리 표시] 사망 동작과 기존 승리 배너가 끝난 뒤 최종 엔딩을 시작한다.
	SetCurrentPhase(EMordenGamePhase::Ending);
	EndingStage = EMordenEndingStage::Victory;
	StopBackgroundMusic(0.2f);
	if (Presentation) { GetWorldTimerManager().SetTimer(VictoryMusicTimer, this, &AProject_MordenGameMode::PlayVictoryMusic, 1.5f); }
	if (Presentation) { Presentation->Banner(TEXT("Victory"), 5.4f); }

	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	if (IsValid(PC))
	{
		EndingPreviousView = PC->GetViewTarget();
		PC->SetIgnoreMoveInput(true);
		PC->SetIgnoreLookInput(true);
		bEndingInputLocked = true;
		if (ACharacter* Player = PC->GetCharacter())
		{
			EndingPlayerState.CaptureAndFreeze(Player, false);
			Player->DisableInput(PC);
		}
	}
	if (IsValid(GameHUDWidget)) { GameHUDWidget->SetVisibility(ESlateVisibility::Collapsed); }
	UpdatePresentation();

	if (GetWorld()->GetMapName().EndsWith(TEXT("L_Morden_Main")))
	{
		GetWorldTimerManager().SetTimer(EndingTimer, this, &AProject_MordenGameMode::BeginEndingCinematic, 5.4f);
		return;
	}

	//[연습 맵 호환] 실제 엔딩의 배경이 없는 맵은 기존 암전으로 마무리한다.
	if (PC && PC->PlayerCameraManager && EndingFadeDuration > 0.f)
	{
		PC->PlayerCameraManager->StartCameraFade(0.f, 1.f, EndingFadeDuration, FLinearColor::Black, false, true);
		GetWorldTimerManager().SetTimer(EndingTimer, this, &AProject_MordenGameMode::HandleEndingFinished, EndingFadeDuration);
	}
	else { HandleEndingFinished(); }
}

void AProject_MordenGameMode::BeginEndingCinematic()
{
	if (CurrentPhase != EMordenGamePhase::Ending || EndingStage != EMordenEndingStage::Victory) { return; }
	EndingStage = EMordenEndingStage::Cinematic;
	StopBackgroundMusic();
	RestoreArenaAtmosphere();
	if (Presentation) { Presentation->Close(); }
	if (EndingPlayerState.Character.IsValid())
	{
		EndingPlayerState.Character->SetActorHiddenInGame(true);
		EndingPlayerState.Character->SetActorEnableCollision(false);
	}
	EndingBossState.CaptureAndFreeze(Cast<ACharacter>(UGameplayStatics::GetActorOfClass(this, AMordenBossCharacter::StaticClass())));

	//[엔딩 재생] 영상에 이미 음악 및 암전이 포함되어 있다.
	if (!PlayEndingSequence(EndingSequence)) { QueueEndingAdvance(); }
}

bool AProject_MordenGameMode::PlayEndingSequence(const TSoftObjectPtr<ULevelSequence>& Asset)
{
	ULevelSequence* Sequence = Asset.LoadSynchronous();
	if (!IsValid(Sequence)) { return false; }

	FMovieSceneSequencePlaybackSettings Settings;
	Settings.bPauseAtEnd = false;
	Settings.FinishCompletionStateOverride = EMovieSceneCompletionModeOverride::ForceRestoreState;
	ALevelSequenceActor* Actor = nullptr;
	EndingSequencePlayer = ULevelSequencePlayer::CreateLevelSequencePlayer(this, Sequence, Settings, Actor);
	EndingSequenceActor = Actor;
	if (!IsValid(EndingSequencePlayer) || !IsValid(EndingSequenceActor)) { return false; }
	const double Duration = EndingSequencePlayer->GetDuration().AsSeconds();
	if (Duration <= 0.0) { return false; }

	EndingSequencePlayer->OnFinished.AddDynamic(this, &AProject_MordenGameMode::QueueEndingAdvance);
	EndingSequencePlayer->OnStop.AddDynamic(this, &AProject_MordenGameMode::QueueEndingAdvance);
	GetWorldTimerManager().SetTimer(EndingTimer, this, &AProject_MordenGameMode::QueueEndingAdvance, static_cast<float>(Duration + 2.0));
	if (auto* Camera = UGameplayStatics::GetPlayerCameraManager(this, 0)) { Camera->StopCameraFade(); }
	EndingSequencePlayer->Play();
	return true;
}

void AProject_MordenGameMode::QueueEndingAdvance()
{
	if (CurrentPhase != EMordenGamePhase::Ending || bEndingAdvanceQueued) { return; }
	bEndingAdvanceQueued = true;
	GetWorldTimerManager().ClearTimer(EndingTimer);
	EndingTimer = GetWorldTimerManager().SetTimerForNextTick(this, &AProject_MordenGameMode::AdvanceEnding);
}

void AProject_MordenGameMode::AdvanceEnding()
{
	bEndingAdvanceQueued = false;
	if (CurrentPhase != EMordenGamePhase::Ending) { return; }

	//[장면 전환] 시퀀스 평가 콜백 밖에서 정리하여 중복 재생과 남은 프레임 제한을 방지한다.
	ClearEndingSequence();
	if (auto* Camera = UGameplayStatics::GetPlayerCameraManager(this, 0))
	{
		Camera->SetManualCameraFade(1.f, FLinearColor::Black, false);
	}
	ClearEndingAudio();
	if (EndingStage == EMordenEndingStage::Cinematic) { BeginEndingCredits(); }
	else if (EndingStage == EMordenEndingStage::Credits) { BeginEndingEpilogue(); }
	else if (EndingStage == EMordenEndingStage::Epilogue) { HandleEndingFinished(); }
}

void AProject_MordenGameMode::BeginEndingCredits()
{
	EndingStage = EMordenEndingStage::Credits;
	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	if (IsValid(PC)) { EndingCreditsWidget = CreateWidget<UMordenEndingCredits>(PC, UMordenEndingCredits::StaticClass()); }
	if (!EndingCreditsWidget || !EndingCreditsWidget->Prepare())
	{
		QueueEndingAdvance();
		return;
	}
	EndingCreditsWidget->AddToViewport(100);
	FInputModeUIOnly Mode;
	Mode.SetWidgetToFocus(EndingCreditsWidget->TakeWidget());
	PC->SetInputMode(Mode);
	EndingCreditsWidget->SetUserFocus(PC);
	PC->bShowMouseCursor = false;
	if (USoundBase* Sound = CreditsMusic.LoadSynchronous())
	{
		EndingAudio = UGameplayStatics::SpawnSound2D(this, Sound, 1.f, 1.f, 0.f, nullptr, false, false);
	}
	GetWorldTimerManager().SetTimer(EndingTimer, this, &AProject_MordenGameMode::QueueEndingAdvance, 64.f);
}

void AProject_MordenGameMode::SkipEndingCredits()
{
	if (CurrentPhase == EMordenGamePhase::Ending && EndingStage == EMordenEndingStage::Credits) { QueueEndingAdvance(); }
}

void AProject_MordenGameMode::BeginEndingEpilogue()
{
	if (EndingCreditsWidget) { EndingCreditsWidget->RemoveFromParent(); EndingCreditsWidget = nullptr; }
	EndingStage = EMordenEndingStage::Epilogue;
	if (auto* PC = UGameplayStatics::GetPlayerController(this, 0)) { PC->SetInputMode(FInputModeGameOnly()); }
	if (!PlayEndingSequence(EpilogueSequence))
	{
		QueueEndingAdvance();
		return;
	}

	//[후일담 음향] 영상에 오디오 트랙이 없으므로 시작 시점에 한 번만 재생한다.
	if (USoundBase* Sound = EpilogueSound.LoadSynchronous())
	{
		EndingAudio = UGameplayStatics::SpawnSound2D(this, Sound, 1.f, 1.f, 0.f, nullptr, false, false);
	}
}

void AProject_MordenGameMode::ClearEndingSequence()
{
	if (IsValid(EndingSequencePlayer))
	{
		EndingSequencePlayer->OnFinished.RemoveDynamic(this, &AProject_MordenGameMode::QueueEndingAdvance);
		EndingSequencePlayer->OnStop.RemoveDynamic(this, &AProject_MordenGameMode::QueueEndingAdvance);
		EndingSequencePlayer->Stop();
	}
	if (IsValid(EndingSequenceActor)) { EndingSequenceActor->Destroy(); }
	EndingSequencePlayer = nullptr;
	EndingSequenceActor = nullptr;
}

void AProject_MordenGameMode::ClearEndingAudio()
{
	if (IsValid(EndingAudio))
	{
		EndingAudio->Stop();
		EndingAudio->DestroyComponent();
	}
	EndingAudio = nullptr;
}

void AProject_MordenGameMode::ClearEnding(bool bKeepLocked)
{
	if (EndingStage == EMordenEndingStage::Inactive) { return; }
	GetWorldTimerManager().ClearTimer(VictoryMusicTimer);
	GetWorldTimerManager().ClearTimer(VictoryFadeTimer);
	StopBackgroundMusic();
	GetWorldTimerManager().ClearTimer(EndingTimer);
	ClearEndingSequence();
	ClearEndingAudio();
	if (EndingCreditsWidget) { EndingCreditsWidget->RemoveFromParent(); EndingCreditsWidget = nullptr; }
	EndingStage = EMordenEndingStage::Inactive;
	bEndingAdvanceQueued = false;

	EndingPlayerState.Restore();
	EndingBossState.Restore();
	if (auto* PC = UGameplayStatics::GetPlayerController(this, 0))
	{
		PC->SetViewTarget(EndingPreviousView.IsValid() ? EndingPreviousView.Get() : PC->GetPawn());
		if (bKeepLocked)
		{
			if (ACharacter* Player = PC->GetCharacter()) { Player->GetCharacterMovement()->DisableMovement(); }
			if (PC->PlayerCameraManager) { PC->PlayerCameraManager->SetManualCameraFade(1.f, FLinearColor::Black, false); }
		}
		else
		{
			if (PC->PlayerCameraManager) { PC->PlayerCameraManager->StopCameraFade(); }
			if (bEndingInputLocked)
			{
				PC->SetIgnoreMoveInput(false);
				PC->SetIgnoreLookInput(false);
				if (PC->GetPawn()) { PC->GetPawn()->EnableInput(PC); }
			}
			PC->SetInputMode(FInputModeGameOnly());
			PC->bShowMouseCursor = false;
			if (GameHUDWidget) { GameHUDWidget->SetVisibility(ESlateVisibility::HitTestInvisible); }
			if (Presentation) { Presentation->Close(); Presentation->Start(PC); }
		}
		PC->FlushPressedKeys();
	}
	EndingPreviousView.Reset();
	bEndingInputLocked = false;
}
void AProject_MordenGameMode::HandleEndingFinished()
{
	//[종료 화면 조건] 엔딩 단계에서 한 번만 생성한다.
	const bool bMainMap = GetWorld()->GetMapName().EndsWith(TEXT("L_Morden_Main"));
	if (CurrentPhase != EMordenGamePhase::Ending || IsValid(EndScreenWidget)
		|| (bMainMap && (EndingStage != EMordenEndingStage::Epilogue || IsValid(EndingSequencePlayer))))
	{
		return;
	}

	APlayerController* PlayerController = UGameplayStatics::GetPlayerController(this, 0);

	if (!IsValid(PlayerController))
	{
		return;
	}

	//[종료 화면 생성] 생성에 성공한 경우에만 다음 처리를 진행한다.
	if (EndScreenWidgetClass)
	{
		EndScreenWidget = CreateWidget<UUserWidget>(PlayerController, EndScreenWidgetClass);
	}

	if (!IsValid(EndScreenWidget))
	{
		//[화면 오류 복구] 위젯 설정이 누락돼도 암전 상태에 갇히지 않게 한다.
		UE_LOG(LogTemp, Error, TEXT("EndScreenWidget creation failed. Restarting arena."));
		RestartCurrentLevel();
		return;
	}

	//[종료 화면 표시] 게임 완료 단계로 전환하고 화면을 표시한다.
	SetCurrentPhase(EMordenGamePhase::EndScreen);
	if (IsValid(GameHUDWidget))
	{
		GameHUDWidget->RemoveFromParent();
		GameHUDWidget = nullptr;
	}
	EndScreenWidget->SetIsFocusable(true);
	EndScreenWidget->AddToViewport(100);

	//[화면 조작] 마우스로 종료 화면을 조작하게 한다.
	FInputModeUIOnly InputMode;
	InputMode.SetWidgetToFocus(EndScreenWidget->TakeWidget());
	PlayerController->SetInputMode(InputMode);
	PlayerController->bShowMouseCursor = true;
}

void AProject_MordenGameMode::FIntroCharacterState::CaptureAndFreeze(ACharacter* InCharacter, bool bHide)
{
	if (!IsValid(InCharacter)) { return; }
	Character = InCharacter;
	bHidden = InCharacter->IsHidden();
	bCollision = InCharacter->GetActorEnableCollision();
	UCharacterMovementComponent* Movement = InCharacter->GetCharacterMovement();
	MovementMode = Movement->MovementMode;
	CustomMovementMode = Movement->CustomMovementMode;
	InCharacter->ConsumeMovementInputVector();
	InCharacter->StopJumping();
	Movement->StopMovementImmediately();
	Movement->DisableMovement();
	if (bHide)
	{
		InCharacter->SetActorEnableCollision(false);
		InCharacter->SetActorHiddenInGame(true);
	}
}

void AProject_MordenGameMode::FIntroCharacterState::Restore()
{
	if (Character.IsValid())
	{
		Character->SetActorHiddenInGame(bHidden);
		Character->SetActorEnableCollision(bCollision);
		Character->GetCharacterMovement()->SetMovementMode(
			static_cast<EMovementMode>(MovementMode), CustomMovementMode);
	}
	Character.Reset();
}

void AProject_MordenGameMode::SetFirstParryCamera()
{
	//[S0 카메라] 첫 만남 마지막 화면과 실시간 카메라의 좌우 방향을 맞춘다.
	if (GetWorld()->GetMapName().EndsWith(TEXT("L_Morden_Main")))
	{
		if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
		{
			PC->SetControlRotation(FRotator(-10.f, -25.f, 0.f));
		}
	}
}

void AProject_MordenGameMode::StartBossIntro()
{
	if (CurrentPhase != EMordenGamePhase::Tutorial || bIsPlayerDeathSequenceActive || bBossIntroPlayed)
	{
		return;
	}

	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	AMordenBossCharacter* Boss = Cast<AMordenBossCharacter>(
		UGameplayStatics::GetActorOfClass(this, AMordenBossCharacter::StaticClass()));
	if (!IsValid(PC) || !PC->GetPawn() || !IsValid(Boss))
	{
		SetCurrentPhase(EMordenGamePhase::FirstParry);
		return;
	}

	//[첫 입장 처리] 중복 재생을 막고 컷씬 동안 기존 게임플레이 입력과 HUD를 차단한다.
	bBossIntroPlayed = true;
	bIntroCompleted = false;
	bIntroViewCaptured = false;
	SetCurrentPhase(EMordenGamePhase::BossIntro);
	IntroPreviousView = PC->GetViewTarget();
	PC->SetIgnoreMoveInput(true);
	PC->SetIgnoreLookInput(true);
	PC->GetPawn()->DisableInput(PC);
	if (IsValid(GameHUDWidget))
	{
		IntroHUDVisibility = GameHUDWidget->GetVisibility();
		GameHUDWidget->SetVisibility(ESlateVisibility::Collapsed);
	}
	UpdatePresentation();

	if (GetWorld()->GetMapName().EndsWith(TEXT("L_Morden_Main")))
	{
		SetFirstParryCamera();
		//[실제 컷씬] 시퀀스의 캐릭터와 중복되지 않도록 실제 플레이어·보스를 숨긴다.
		IntroPlayerState.CaptureAndFreeze(PC->GetCharacter());
		IntroBossState.CaptureAndFreeze(Boss);
		if (!PlayBossIntroSequence())
		{
			FinishBossIntro();
		}
		return;
	}

	//[연습 맵 호환] 기존 임시 등장 연출을 유지한다.
	if (BossIntroDuration > 0.f)
	{
		const FVector Target = Boss->GetActorLocation() + FVector::UpVector * 35.f;
		const FVector Eye = Target + Boss->GetActorForwardVector() * 340.f
			+ Boss->GetActorRightVector() * 85.f - FVector::UpVector * 55.f;
		IntroCamera = GetWorld()->SpawnActor<ACameraActor>(Eye, (Target - Eye).Rotation());
	}
	if (!IntroCamera.IsValid())
	{
		FinishBossIntro();
		return;
	}
	if (ACharacter* Player = PC->GetCharacter())
	{
		Player->ConsumeMovementInputVector();
		Player->StopJumping();
		Player->GetCharacterMovement()->StopMovementImmediately();
	}
	PC->SetViewTargetWithBlend(IntroCamera.Get(), FMath::Min(0.35f, BossIntroDuration * 0.3f), VTBlend_Cubic);
	GetWorldTimerManager().SetTimer(BossIntroTimer, this, &AProject_MordenGameMode::FinishBossIntro, BossIntroDuration);
}

bool AProject_MordenGameMode::PlayBossIntroSequence()
{
	ULevelSequence* Sequence = BossIntroSequence.LoadSynchronous();
	if (!IsValid(Sequence)) { return false; }

	//[재생 설정] 마지막 카메라를 보존하고 인계 직전에 Stop하여 프레임 제한을 복원한다.
	FMovieSceneSequencePlaybackSettings Settings;
	Settings.bPauseAtEnd = true;
	Settings.FinishCompletionStateOverride = EMovieSceneCompletionModeOverride::ForceRestoreState;
	ALevelSequenceActor* SequenceActor = nullptr;
	IntroSequencePlayer = ULevelSequencePlayer::CreateLevelSequencePlayer(this, Sequence, Settings, SequenceActor);
	IntroSequenceActor = SequenceActor;
	if (!IsValid(IntroSequencePlayer) || !IsValid(IntroSequenceActor)) { return false; }

	IntroSequencePlayer->OnSequenceUpdated().AddUObject(this, &AProject_MordenGameMode::CaptureBossIntroView);
	IntroSequencePlayer->OnFinished.AddDynamic(this, &AProject_MordenGameMode::HandleBossIntroSequenceFinished);
	IntroSequencePlayer->OnStop.AddDynamic(this, &AProject_MordenGameMode::HandleBossIntroSequenceStopped);
	IntroDuration = IntroSequencePlayer->GetDuration().AsSeconds();
	if (IntroDuration <= 0.0) { return false; }

	//[재생 실패 복구] 종료 신호가 누락되더라도 첫 패링으로 진행한다.
	GetWorldTimerManager().SetTimer(BossIntroTimer, this, &AProject_MordenGameMode::FinishBossIntro, static_cast<float>(IntroDuration + 2.0));
	IntroSequencePlayer->Play();
	return true;
}

void AProject_MordenGameMode::CaptureBossIntroView(const UMovieSceneSequencePlayer& SequencePlayer,
	FFrameTime Current, FFrameTime Previous)
{
	if (!IsValid(IntroSequencePlayer)) { return; }
	if (const UCameraComponent* Camera = IntroSequencePlayer->GetActiveCameraComponent())
	{
		IntroViewLocation = Camera->GetComponentLocation();
		IntroViewRotation = Camera->GetComponentRotation();
		IntroViewFOV = Camera->FieldOfView;
		bIntroViewCaptured = true;
	}

	//[마지막 프레임 인계] 시퀀스 평가 중 정리하지 않고 마지막 자세가 적용된 다음 틱에 종료한다.
	if (!bIntroCompleted && SequencePlayer.GetCurrentTime().AsSeconds() >= IntroDuration - 1.0 / 60.0 - 0.001)
	{
		HandleBossIntroSequenceFinished();
	}
}

void AProject_MordenGameMode::HandleBossIntroSequenceFinished()
{
	if (CurrentPhase != EMordenGamePhase::BossIntro || bIntroCompleted) { return; }
	bIntroCompleted = true;
	GetWorldTimerManager().ClearTimer(BossIntroTimer);
	BossIntroTimer = GetWorldTimerManager().SetTimerForNextTick(this, &AProject_MordenGameMode::FinishBossIntro);
}

void AProject_MordenGameMode::HandleBossIntroSequenceStopped()
{
	if (CurrentPhase != EMordenGamePhase::BossIntro || bIntroCompleted) { return; }
	GetWorldTimerManager().ClearTimer(BossIntroTimer);
	BossIntroTimer = GetWorldTimerManager().SetTimerForNextTick(this, &AProject_MordenGameMode::FinishBossIntro);
}

void AProject_MordenGameMode::FinishBossIntro()
{
	//[진행 보호] 정상 종료와 실패 모두 한 번만 첫 패링으로 넘긴다.
	if (CurrentPhase != EMordenGamePhase::BossIntro || bIsPlayerDeathSequenceActive) { return; }

	SetFirstParryCamera();
	SetCurrentPhase(EMordenGamePhase::FirstParry);
	UpdatePresentation();
	if (AMordenBossCharacter* Boss = Cast<AMordenBossCharacter>(
		UGameplayStatics::GetActorOfClass(this, AMordenBossCharacter::StaticClass())))
	{
		Boss->StartAttack();
	}
}

void AProject_MordenGameMode::DestroyIntroCamera()
{
	GetWorldTimerManager().ClearTimer(IntroCameraCleanupTimer);
	if (IntroCamera.IsValid())
	{
		IntroCamera->Destroy();
	}
	IntroCamera.Reset();
}

void AProject_MordenGameMode::ClearBossIntro(bool bBlendToPlayer)
{
	if (CurrentPhase != EMordenGamePhase::BossIntro) { return; }

	//[시퀀스 정리] 종료 콜백을 해제한 뒤 Stop하여 스폰된 연출 배우와 프레임 제한을 복원한다.
	GetWorldTimerManager().ClearTimer(BossIntroTimer);
	if (IsValid(IntroSequencePlayer))
	{
		IntroSequencePlayer->OnSequenceUpdated().RemoveAll(this);
		IntroSequencePlayer->OnFinished.RemoveDynamic(this, &AProject_MordenGameMode::HandleBossIntroSequenceFinished);
		IntroSequencePlayer->OnStop.RemoveDynamic(this, &AProject_MordenGameMode::HandleBossIntroSequenceStopped);
		IntroSequencePlayer->Stop();
	}
	if (IsValid(IntroSequenceActor)) { IntroSequenceActor->Destroy(); }
	IntroSequencePlayer = nullptr;
	IntroSequenceActor = nullptr;
	IntroPlayerState.Restore();
	IntroBossState.Restore();

	DestroyIntroCamera();
	if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
	{
		AActor* Target = IntroPreviousView.IsValid() ? IntroPreviousView.Get() : PC->GetPawn();
		if (bBlendToPlayer && bIntroViewCaptured && IsValid(Target))
		{
			//[카메라 인계] 마지막 컷의 카메라를 보존하여 첫 패링 0.4배속에서도 실제 약 1.2초에 걸쳐 전환한다.
			IntroCamera = GetWorld()->SpawnActor<ACameraActor>(IntroViewLocation, IntroViewRotation);
			if (IntroCamera.IsValid())
			{
				IntroCamera->GetCameraComponent()->SetFieldOfView(IntroViewFOV);
				PC->SetViewTarget(IntroCamera.Get());
				const float BlendTime = 1.2f * FMath::Clamp(FirstParryTimeDilation, 0.05f, 1.f);
				PC->SetViewTargetWithBlend(Target, BlendTime, VTBlend_Cubic);
				GetWorldTimerManager().SetTimer(IntroCameraCleanupTimer, this,
					&AProject_MordenGameMode::DestroyIntroCamera, BlendTime + 0.1f);
			}
		}
		if (!IntroCamera.IsValid()) { PC->SetViewTarget(Target); }
		PC->SetIgnoreMoveInput(false);
		PC->SetIgnoreLookInput(false);
		PC->FlushPressedKeys();
		if (PC->GetPawn() && !bIsPlayerDeathSequenceActive)
		{
			PC->GetPawn()->EnableInput(PC);
		}
	}
	if (IsValid(GameHUDWidget))
	{
		GameHUDWidget->SetVisibility(IntroHUDVisibility);
	}
	IntroPreviousView.Reset();
	bIntroViewCaptured = false;
	bIntroCompleted = false;
}

void AProject_MordenGameMode::RecordTutorialCrouch()
{
	if (bGuidedTutorial && CurrentPhase == EMordenGamePhase::Tutorial && CurrentLesson == EMordenLesson::Crouch)
	{
		bCrouchedDuringLesson = true;
	}
}

void AProject_MordenGameMode::RecordTutorialRoll()
{
	if (!bGuidedTutorial || CurrentPhase != EMordenGamePhase::Tutorial || CurrentLesson != EMordenLesson::Roll)
	{
		return;
	}

	//[구르기 기록] 출구에 먼저 도착했어도 다시 통과할 필요 없이 진행한다.
	bRolledDuringLesson = true;
	if (bReachedRollExit) { CompleteLesson(EMordenLesson::Roll); }
}

void AProject_MordenGameMode::CompleteLesson(EMordenLesson Completed)
{
	if (!bGuidedTutorial || CurrentPhase != EMordenGamePhase::Tutorial)
	{
		return;
	}

	//[넝쿨 기록] 출구에 닿기 전에 넝쿨을 제거해도 진행이 막히지 않는다.
	if (Completed == EMordenLesson::Attack)
	{
		bVineCleared = true;
	}
	if (Completed != CurrentLesson || CurrentLesson == EMordenLesson::Gate)
	{
		return;
	}
	//[앉기 통과] 돌 틈을 벗어나 일어선 뒤에도 이번 구간에서 실제로 앉았던 기록을 인정한다.
	if (Completed == EMordenLesson::Crouch && !bCrouchedDuringLesson) { return; }
	//[구르기 통과] 낙석 피격 여부와 무관하게 구르기와 출구 도달을 모두 확인한다.
	if (Completed == EMordenLesson::Roll)
	{
		bReachedRollExit = true;
		if (!bRolledDuringLesson) { return; }
	}

	CurrentLesson = static_cast<EMordenLesson>(static_cast<uint8>(CurrentLesson) + 1);
	if (auto* Player = UGameplayStatics::GetPlayerCharacter(this, 0)) { MordenAudio::At(this, TEXT("SFX_Temp_C2_Checkpoint_01"), Player->GetActorLocation()); }
	if (CurrentLesson == EMordenLesson::Crouch)
	{
		const auto* Player = UGameplayStatics::GetPlayerCharacter(this, 0);
		bCrouchedDuringLesson = Player && Player->bIsCrouched;
	}
	if (CurrentLesson == EMordenLesson::Roll)
	{
		bRolledDuringLesson = false;
		bReachedRollExit = false;
	}
	if (CurrentLesson == EMordenLesson::Attack && bVineCleared)
	{
		CurrentLesson = EMordenLesson::Gate;
	}
	if (TutorialGuide)
	{
		TutorialGuide->ShowLesson(CurrentLesson);
	}
	if (CanEnterArena())
	{
		for (TActorIterator<AMordenArenaEntrance> It(GetWorld()); It; ++It)
		{
			It->RefreshEntranceState();
		}
	}
}
