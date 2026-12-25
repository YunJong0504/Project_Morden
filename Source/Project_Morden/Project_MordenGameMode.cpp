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

AProject_MordenGameMode::AProject_MordenGameMode()
{
	//[기본 시작 화면] 별도 위젯 에셋이 없어도 시작 화면을 사용할 수 있게 한다.
	StartScreenWidgetClass = UMordenStartScreen::StaticClass();
}

void AProject_MordenGameMode::BeginPlay()
{
	Super::BeginPlay();

	if (GetWorld()->GetMapName().EndsWith(TEXT("L_Morden_Main_20261225")))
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

	//[메인 맵 시작] 전용 시작 지점이 있으면 첫 패링 단계로 시작한다.
	for (TActorIterator<APlayerStart> It(GetWorld()); It; ++It)
	{
		APlayerStart* Start = *It;

		if (IsValid(Start) && Start->PlayerStartTag == FName(TEXT("MordenArenaStart")))
		{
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
	ClearBossIntro();
	GetWorldTimerManager().ClearTimer(PresentationTimer);
	GetWorldTimerManager().ClearTimer(FirstParryRelease);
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
		ClearBossIntro();
	}

	//[엔딩 중단] 다른 단계로 전환하면 남은 예약과 암전을 해제한다.
	if (CurrentPhase == EMordenGamePhase::Ending && NewPhase != CurrentPhase)
	{
		GetWorldTimerManager().ClearTimer(EndingTimer);
		if (NewPhase != EMordenGamePhase::EndScreen)
		{
			if (APlayerCameraManager* Camera = UGameplayStatics::GetPlayerCameraManager(this, 0))
			{
				Camera->StopCameraFade();
			}
		}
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

	//[첫 패링 연출] 일반 패링과 분리해 첫 성공 때만 조작과 보스의 다음 행동을 보류한다.
	if (Presentation)
	{
		auto* PC = UGameplayStatics::GetPlayerController(this, 0);
		if (PC && PC->GetPawn())
		{
			PC->GetPawn()->DisableInput(PC);
			UGameplayStatics::SetGlobalTimeDilation(this, 1.f);
			GetWorldTimerManager().SetTimer(FirstParryRelease, FTimerDelegate::CreateWeakLambda(this, [this]()
			{
				if (CurrentPhase != EMordenGamePhase::FirstParry || bIsPlayerDeathSequenceActive) { return; }
				auto* Controller = UGameplayStatics::GetPlayerController(this, 0);
				if (Controller && Controller->GetPawn()) { Controller->GetPawn()->EnableInput(Controller); }
				SetCurrentPhase(EMordenGamePhase::Combat);
				Presentation->Banner(TEXT("BossName"), 3.5f);
			}), 1.1f, false);
			return;
		}
	}

	//[전투 시작] 기존 패링 반응과 강화 기회는 유지한다.
	SetCurrentPhase(EMordenGamePhase::Combat);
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

	//[엔딩 단계 진입] 보스 처치 이후의 진행 단계로 전환한다.
	SetCurrentPhase(EMordenGamePhase::Ending);
	if (Presentation) { Presentation->Banner(TEXT("Victory"), 5.4f); }

	//[엔딩 조작 차단] 플레이어의 이동·공격 등 새로운 입력을 막는다.
	APlayerController* PlayerController = UGameplayStatics::GetPlayerController(this, 0);

	AProject_MordenCharacter* Player = Cast<AProject_MordenCharacter>(UGameplayStatics::GetPlayerCharacter(this, 0));

	if (IsValid(PlayerController) && IsValid(Player))
	{
		Player->DisableInput(PlayerController);

		//[엔딩 이동 정지] 남아 있는 이동 입력과 진행 중인 이동을 멈춘다.
		Player->ConsumeMovementInputVector();
		Player->StopJumping();
		Player->GetCharacterMovement()->StopMovementImmediately();
		Player->GetCharacterMovement()->DisableMovement();
	}

	//[전투 화면 정리] 암전 시작과 동시에 체력바와 안내를 제거한다.
	if (IsValid(GameHUDWidget))
	{
		GameHUDWidget->RemoveFromParent();
		GameHUDWidget = nullptr;
	}

	//[임시 엔딩 연출] 현재 전투 장면을 검게 전환하고 종료 화면 뒤에도 암전을 유지한다.
	APlayerCameraManager* Camera = UGameplayStatics::GetPlayerCameraManager(this, 0);
	if (!IsValid(Camera) || EndingFadeDuration <= 0.f)
	{
		HandleEndingFinished();
		return;
	}
	Camera->StartCameraFade(0.f, 1.f, EndingFadeDuration, FLinearColor::Black, false, true);
	GetWorldTimerManager().SetTimer(EndingTimer, this, &AProject_MordenGameMode::HandleEndingFinished, EndingFadeDuration);
}

void AProject_MordenGameMode::HandleEndingFinished()
{
	//[종료 화면 조건] 엔딩 단계에서 한 번만 생성한다.
	if (CurrentPhase != EMordenGamePhase::Ending || IsValid(EndScreenWidget))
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
	EndScreenWidget->SetIsFocusable(true);
	EndScreenWidget->AddToViewport(100);

	//[화면 조작] 마우스로 종료 화면을 조작하게 한다.
	FInputModeUIOnly InputMode;
	InputMode.SetWidgetToFocus(EndScreenWidget->TakeWidget());
	PlayerController->SetInputMode(InputMode);
	PlayerController->bShowMouseCursor = true;
}

void AProject_MordenGameMode::StartBossIntro()
{
	if (CurrentPhase != EMordenGamePhase::Tutorial || bIsPlayerDeathSequenceActive)
	{
		return;
	}

	//[임시 구도] 보스 정면에서 살짝 비껴 선 위치로 카메라를 옮긴다.
	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	AActor* Boss = UGameplayStatics::GetActorOfClass(this, AMordenBossCharacter::StaticClass());
	if (IsValid(PC) && PC->GetPawn() && IsValid(Boss) && BossIntroDuration > 0.f)
	{
		const FVector Target = Boss->GetActorLocation() + FVector::UpVector * 35.f;
		const FVector Eye = Target + Boss->GetActorForwardVector() * 340.f
			+ Boss->GetActorRightVector() * 85.f - FVector::UpVector * 55.f;
		IntroCamera = GetWorld()->SpawnActor<ACameraActor>(Eye, (Target - Eye).Rotation());
	}

	//[연출 생략] 카메라를 만들 수 없어도 진행을 막지 않는다.
	if (!IntroCamera.IsValid())
	{
		SetCurrentPhase(EMordenGamePhase::FirstParry);
		return;
	}

	SetCurrentPhase(EMordenGamePhase::BossIntro);
	IntroPreviousView = PC->GetViewTarget();
	PC->SetViewTargetWithBlend(IntroCamera.Get(), FMath::Min(0.35f, BossIntroDuration * 0.3f), VTBlend_Cubic);
	PC->SetIgnoreMoveInput(true);
	PC->SetIgnoreLookInput(true);
	PC->GetPawn()->DisableInput(PC);
	if (ACharacter* Player = PC->GetCharacter())
	{
		Player->ConsumeMovementInputVector();
		Player->StopJumping();
		Player->GetCharacterMovement()->StopMovementImmediately();
	}
	if (IsValid(GameHUDWidget))
	{
		IntroHUDVisibility = GameHUDWidget->GetVisibility();
		GameHUDWidget->SetVisibility(ESlateVisibility::Collapsed);
	}
	GetWorldTimerManager().SetTimer(BossIntroTimer, this, &AProject_MordenGameMode::FinishBossIntro, BossIntroDuration);
}

void AProject_MordenGameMode::FinishBossIntro()
{
	//[진행 보호] 사망이나 재도전으로 전환한 상태를 덮어쓰지 않는다.
	if (CurrentPhase == EMordenGamePhase::BossIntro && !bIsPlayerDeathSequenceActive)
	{
		SetCurrentPhase(EMordenGamePhase::FirstParry);
	}
}

void AProject_MordenGameMode::ClearBossIntro()
{
	if (CurrentPhase != EMordenGamePhase::BossIntro)
	{
		return;
	}

	//[연출 종료] 정상 종료와 중간 전환에서 같은 방식으로 복구한다.
	GetWorldTimerManager().ClearTimer(BossIntroTimer);
	if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
	{
		PC->SetViewTarget(IntroPreviousView.IsValid() ? IntroPreviousView.Get() : PC->GetPawn());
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
	if (IntroCamera.IsValid())
	{
		IntroCamera->Destroy();
	}
	IntroCamera.Reset();
	IntroPreviousView.Reset();
}

void AProject_MordenGameMode::RecordTutorialCrouch()
{
	if (bGuidedTutorial && CurrentPhase == EMordenGamePhase::Tutorial && CurrentLesson == EMordenLesson::Crouch)
	{
		bCrouchedDuringLesson = true;
	}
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
	CurrentLesson = static_cast<EMordenLesson>(static_cast<uint8>(CurrentLesson) + 1);
	if (CurrentLesson == EMordenLesson::Crouch)
	{
		const auto* Player = UGameplayStatics::GetPlayerCharacter(this, 0);
		bCrouchedDuringLesson = Player && Player->bIsCrouched;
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
