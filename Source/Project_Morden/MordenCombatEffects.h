#pragma once

#include "CoreMinimal.h"
#include "Misc/PackageName.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"

namespace MordenCombatEffects
{
//[전투 효과] 전달 에셋의 경로를 통일하고 필요한 경우 파라미터 설정 뒤 활성화한다.
inline UNiagaraSystem* Load(const TCHAR* RelativePath)
{
	const FString Path = FString(TEXT("/Game/ProjectMorden/VFX/")) + RelativePath;
	return LoadObject<UNiagaraSystem>(nullptr, *(Path + TEXT(".") + FPackageName::GetShortName(Path)));
}

inline UNiagaraComponent* At(const UObject* Context, const TCHAR* RelativePath, const FVector& Location, bool bActivate = true)
{
	auto* System = Load(RelativePath);
	return System ? UNiagaraFunctionLibrary::SpawnSystemAtLocation(Context, System, Location,
		FRotator::ZeroRotator, FVector::OneVector, true, bActivate, ENCPoolMethod::None, false) : nullptr;
}

inline UNiagaraComponent* Attached(const TCHAR* RelativePath, USceneComponent* Parent,
	const FVector& RelativeLocation = FVector::ZeroVector, bool bActivate = true)
{
	if (!IsValid(Parent)) { return nullptr; }
	auto* System = Load(RelativePath);
	return System ? UNiagaraFunctionLibrary::SpawnSystemAttached(System, Parent, NAME_None,
		RelativeLocation, FRotator::ZeroRotator, EAttachLocation::KeepRelativeOffset,
		true, bActivate, ENCPoolMethod::None, false) : nullptr;
}

inline void Stop(TObjectPtr<UNiagaraComponent>& Effect, bool bImmediate = true)
{
	if (IsValid(Effect))
	{
		if (bImmediate) { Effect->DeactivateImmediate(); }
		else { Effect->Deactivate(); }
	}
	Effect = nullptr;
}
}
