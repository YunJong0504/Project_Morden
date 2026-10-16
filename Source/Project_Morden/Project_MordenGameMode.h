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

protected:
	//[진행 상태] 현재 게임 단계. 상태 전환 기능은 이후에 구현한다.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Game Flow")
	EMordenGamePhase CurrentPhase = EMordenGamePhase::StartScreen;
};



