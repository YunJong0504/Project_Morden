// Copyright Epic Games, Inc. All Rights Reserved.

#include "Project_MordenGameMode.h"
#include "Kismet/GameplayStatics.h"

AProject_MordenGameMode::AProject_MordenGameMode()
{
	// stub
}

EMordenGamePhase AProject_MordenGameMode::GetCurrentPhase() const
{
	//[진행 상태 조회] 저장된 현재 게임 단계를 호출한 쪽에 돌려준다.
	return CurrentPhase;
}

void AProject_MordenGameMode::SetCurrentPhase(EMordenGamePhase NewPhase)
{
	//[진행 상태 변경] 전달받은 새 단계를 현재 상태에 저장한다.
	CurrentPhase = NewPhase;
}

void AProject_MordenGameMode::RestartCurrentLevel()
{
	//[현재 맵 확인] 에디터 플레이용 접두사를 제외한 맵 이름을 가져온다.
	const FString CurrentLevelName = UGameplayStatics::GetCurrentLevelName(this, true);

	if (CurrentLevelName.IsEmpty())
	{
		return;
	}

	//[맵 재시작] 현재 맵을 다시 불러와 배치된 초기 상태로 시작한다.
	UGameplayStatics::OpenLevel(this, FName(*CurrentLevelName), true);
}