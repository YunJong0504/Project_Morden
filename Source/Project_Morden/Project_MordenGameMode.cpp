// Copyright Epic Games, Inc. All Rights Reserved.

#include "Project_MordenGameMode.h"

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