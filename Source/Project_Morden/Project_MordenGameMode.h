// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "Project_MordenGameMode.generated.h"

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
	EndScreen    // 게임 완료 후 종료 화면
};

/**
 *  Simple GameMode for a third person game
 */
UCLASS(abstract)
class AProject_MordenGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	
	/** Constructor */
	AProject_MordenGameMode();

	//[진행 상태 조회] 현재 게임 단계를 반환한다. 상태는 변경하지 않는다.
	UFUNCTION(BlueprintPure, Category="Game Flow")
	EMordenGamePhase GetCurrentPhase() const;

	//[진행 상태 변경] 전달받은 단계로 현재 상태를 변경한다. 화면 전환은 아직 처리하지 않는다.
	UFUNCTION(BlueprintCallable, Category="Game Flow")
	void SetCurrentPhase(EMordenGamePhase NewPhase);

	//[현재 맵 재시작] 맵을 다시 불러와 플레이 상태를 초기화한다.
	UFUNCTION(BlueprintCallable, Category="Game Flow")
	void RestartCurrentLevel();

protected:
	//[진행 상태] 현재 게임 단계. 상태 전환 기능은 이후에 구현한다.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Game Flow")
	EMordenGamePhase CurrentPhase = EMordenGamePhase::StartScreen;
};



