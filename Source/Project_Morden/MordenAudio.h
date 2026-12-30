#pragma once

#include "CoreMinimal.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"

namespace MordenAudio
{
//[전달 음향] 기존 프로젝트 안의 원본 에셋 경로를 사용한다.
inline USoundBase* Load(const TCHAR* Folder, const TCHAR* Name)
{
	const FString Path = FString(TEXT("/Game/ProjectMorden/Audio/")) + Folder + Name;
	return LoadObject<USoundBase>(nullptr, *(Path + TEXT(".") + Name));
}

inline void At(const UObject* Context, const TCHAR* Name, const FVector& Location)
{
	if (auto* Sound = Load(TEXT("Temp/"), Name)) { UGameplayStatics::PlaySoundAtLocation(Context, Sound, Location); }
}

inline void UI(const UObject* Context, const TCHAR* Name)
{
	if (auto* Sound = Load(TEXT("Temp/"), Name)) { UGameplayStatics::PlaySound2D(Context, Sound); }
}
}
