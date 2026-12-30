// Fill out your copyright notice in the Description page of Project Settings.


#include "MordenTutorialRockfall.h"
#include "Components/SphereComponent.h"
#include "Project_MordenCharacter.h"
#include "Kismet/KismetSystemLibrary.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "NiagaraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Animation/AnimSequence.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Kismet/GameplayStatics.h"
#include "Components/AudioComponent.h"
#include "Sound/AmbientSound.h"
#include "Sound/SoundBase.h"
#include "EngineUtils.h"

namespace
{
struct FRockPresentation
{
	FVector Origin;
	FVector Landing;
	FVector Break;
	float BreakSeconds;
};

//[전달 동작 위치] 남융 S299 기준 월드 좌표와 파괴 시간.
const FRockPresentation DeliveredRocks[] = {
	{FVector(-4870.22, -4175.17, 1704.56), FVector(-4870, -4175, 542), FVector(-4652, 870, 6), 22.583f},
	{FVector(-4789.65, -3483.74, 1520.31), FVector(-4790, -3514, 358), FVector(-4551, 925, 6), 16.350f},
	{FVector(-4832.30, -2871.57, 1350.39), FVector(-4832, -2872, 188), FVector(-4449, 931, 6), 16.800f}
};

const TCHAR* RockAssetRoot = TEXT("/Game/ProjectMorden/Tutorial/Rockfall_20261227/");

template <typename T>
T* LoadRockAsset(const FString& Folder, const FString& Name)
{
	return LoadObject<T>(nullptr, *(Folder + Name + TEXT(".") + Name));
}

void SpawnRockEffect(const UObject* WorldContext, UNiagaraSystem* Effect, const FVector& Location)
{
	if (Effect) { UNiagaraFunctionLibrary::SpawnSystemAtLocation(WorldContext, Effect, Location); }
}
}

// Sets default values
AMordenTutorialRockfall::AMordenTutorialRockfall()
{
	//[낙석 갱신] 실제 돌이 발동한 동안에만 위치를 갱신한다.
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	//[낙석 발동 범위] 반경 5m의 구체를 만들고 액터의 루트로 지정한다.
	TriggerSphere = CreateDefaultSubobject<USphereComponent>(TEXT("TriggerSphere"));
	SetRootComponent(TriggerSphere);
	TriggerSphere->InitSphereRadius(500.f);

	//[낙석 감지 설정] 통행을 막지 않고 Pawn 채널의 겹침만 감지한다.
	TriggerSphere->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	TriggerSphere->SetCollisionResponseToAllChannels(ECR_Ignore);
	TriggerSphere->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	TriggerSphere->SetGenerateOverlapEvents(true);

	RockVisual = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("DeliveredRockVisual"));
	RockVisual->SetupAttachment(TriggerSphere);
	RockVisual->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	RockVisual->SetGenerateOverlapEvents(false);
	RockVisual->SetHiddenInGame(true);
	RockVisual->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
	RockVisual->bEnableUpdateRateOptimizations = false;
}

// Called when the game starts or when spawned
void AMordenTutorialRockfall::BeginPlay()
{
	Super::BeginPlay();
	
	ImpactPoint = GetActorLocation();
	if (ActorHasTag(TEXT("MordenBoulder")))
	{
		BindBoulder();
		BindDeliveredRock();
	}
	RockVisual->SetComponentTickEnabled(false);

	//[낙석 겹침 연결] 감지 구체가 액터에 들어오면 발동 조건을 검사한다.
	TriggerSphere->OnComponentBeginOverlap.AddDynamic(this, &AMordenTutorialRockfall::OnTriggerBeginOverlap);
}

void AMordenTutorialRockfall::BindBoulder()
{
	//[돌 연결] 레벨이 달라도 수평 위치가 일치하는 원본 돌만 찾는다.
	UClass* Class = LoadClass<AActor>(nullptr, TEXT("/Game/ProjectMorden/Tutorial/Boulder_v01/BP_Tut_FallingBoulder.BP_Tut_FallingBoulder_C"));
	if (!Class) { return; }
	for (TActorIterator<AActor> It(GetWorld(), Class); It; ++It)
	{
		if (FVector::Dist2D(It->GetActorLocation(), GetActorLocation()) > 30.f) { continue; }
		auto* Mesh = It->FindComponentByClass<UStaticMeshComponent>();
		if (!Mesh || !Mesh->GetStaticMesh()) { continue; }
		Boulder = Mesh;
		DropStart = Mesh->GetComponentLocation();
		//[판정 분리] 이동 중 밀어내지 않고 착지 순간에만 피격을 검사한다.
		Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		FCollisionQueryParams Params(SCENE_QUERY_STAT(RockfallFloor), false, *It);
		Params.AddIgnoredActor(this);
		FHitResult Ground;
		//[경사로] 캐릭터를 막는 바닥의 법선과 돌 반경으로 접촉 위치를 맞춘다.
		if (GetWorld()->LineTraceSingleByChannel(Ground, DropStart, DropStart - FVector::UpVector * 650.f, ECC_Pawn, Params)
			&& Ground.ImpactNormal.Z > 0.5f && !Cast<APawn>(Ground.GetActor()))
		{
			ImpactPoint = Ground.ImpactPoint;
		}
		const float Radius = Mesh->Bounds.BoxExtent.Z;
		const float Lift = Radius / FMath::Max(Ground.ImpactNormal.Z, 0.8f);
		DropEnd = ImpactPoint + FVector::UpVector * Lift + (DropStart - Mesh->Bounds.Origin);
		FallSeconds = FMath::Min(WarningDuration, FMath::Sqrt(2.f * FMath::Max(1.f, float(DropStart.Z - DropEnd.Z)) / 980.f));
		break;
	}
	if (!Boulder.IsValid())
	{
		UE_LOG(LogTemp, Warning, TEXT("낙석 메시 연결 실패 %s"), *GetName());
		return;
	}
	for (TActorIterator<AAmbientSound> It(GetWorld()); It; ++It)
	{
		if (FVector::Dist2D(It->GetActorLocation(), DropStart) > 30.f) { continue; }
		auto* Audio = It->GetAudioComponent();
		if (!Audio || !Audio->Sound) { continue; }
		const FString Name = Audio->Sound->GetName();
		if (Name.Contains(TEXT("RockWarn"))) { WarningSound = Audio; }
		if (Name.Contains(TEXT("RockImpact"))) { ImpactSound = Audio; }
	}
}

bool AMordenTutorialRockfall::BindDeliveredRock()
{
	//[배치 선택] 기존 감지 지점에서 가장 가까운 전달 낙석을 연결한다.
	int32 Index = INDEX_NONE;
	float Distance = 180.f;
	for (int32 I = 0; I < UE_ARRAY_COUNT(DeliveredRocks); ++I)
	{
		const float CandidateDistance = FVector::Dist2D(GetActorLocation(), DeliveredRocks[I].Origin);
		if (CandidateDistance < Distance)
		{
			Index = I;
			Distance = CandidateDistance;
		}
	}
	if (Index == INDEX_NONE) { return false; }

	const int32 Number = Index + 1;
	const FString Folder = FString(RockAssetRoot) + FString::Printf(TEXT("Rock%d/"), Number);
	const FString Name = FString::Printf(TEXT("SK_TutRock_%d"), Number);
	auto* Mesh = LoadRockAsset<USkeletalMesh>(Folder, Name);
	RockAnimation = LoadRockAsset<UAnimSequence>(Folder, Name + TEXT("_Anim"));
	if (!Mesh || !RockAnimation)
	{
		RockAnimation = nullptr;
		UE_LOG(LogTemp, Warning, TEXT("최종 낙석 %d 로드 실패, 기존 낙석 사용"), Number);
		return false;
	}

	const FRockPresentation& Data = DeliveredRocks[Index];
	DeliveredRockIndex = Number;
	ImpactPoint = Data.Landing;
	BreakPoint = Data.Break;
	BreakTime = Data.BreakSeconds;
	//[동작 원점] 루트 본의 100배 스케일이 에셋에 포함되어 있으므로 컴포넌트 스케일은 1로 둔다.
	RockVisual->SetSkeletalMesh(Mesh);
	RockVisual->SetWorldTransform(FTransform(FRotator::ZeroRotator, Data.Origin, FVector::OneVector));
	RockVisual->SetAnimationMode(EAnimationMode::AnimationSingleNode);
	RockVisual->SetAnimation(RockAnimation);
	RockVisual->SetPosition(0.f, false);
	RockVisual->Stop();
	for (int32 Slot = 0; Slot < RockVisual->GetNumMaterials(); ++Slot)
	{
		if (auto* Material = RockVisual->CreateDynamicMaterialInstance(Slot))
		{
			Material->SetScalarParameterValue(TEXT("T"), -1.f);
			RockMaterials.Add(Material);
		}
	}
	LandEffect = LoadRockAsset<UNiagaraSystem>(RockAssetRoot, TEXT("NS_TutRock_Land"));
	HopEffect = LoadRockAsset<UNiagaraSystem>(RockAssetRoot, TEXT("NS_TutRock_Hop"));
	BreakEffect = LoadRockAsset<UNiagaraSystem>(RockAssetRoot, TEXT("NS_TutRock_Break"));
	const FString AudioFolder = TEXT("/Game/ProjectMorden/Audio/Temp/");
	FallSound = LoadRockAsset<USoundBase>(AudioFolder, TEXT("SW_RockFall_S289"));
	RollSound = LoadRockAsset<USoundBase>(AudioFolder, FString::Printf(TEXT("SW_RockRoll_S289_%d"), Number));
	BreakSound = LoadRockAsset<USoundBase>(AudioFolder, TEXT("SW_RockBreak_S289"));

	//[기존 돌 숨김] 새 에셋이 준비된 경우에만 구형 돌을 숨겨 이중 출현을 막는다.
	if (Boulder.IsValid())
	{
		Boulder->GetOwner()->SetActorHiddenInGame(true);
		Boulder->GetOwner()->SetActorEnableCollision(false);
	}
	if (WarningSound.IsValid()) { WarningSound->Stop(); }
	if (ImpactSound.IsValid()) { ImpactSound->Stop(); }
	return true;
}

void AMordenTutorialRockfall::TickDeliveredRock(float DeltaTime)
{
	Elapsed += DeltaTime;
	RockVisual->SetPosition(FMath::Min(Elapsed, RockAnimation->GetPlayLength()), false);
	//[착지] 기존 피격 판정은 1.5초, 굴러가는 동안에는 추가 피해를 주지 않는다.
	if (RockStage == EMordenRockfallStage::Falling && Elapsed >= WarningDuration)
	{
		HandleRockfallImpact();
	}
	if (RockStage == EMordenRockfallStage::Rolling)
	{
		if (Elapsed >= BreakTime) { BreakDeliveredRock(); }
		else { UpdateHopEffect(); }
	}
	if (RockStage == EMordenRockfallStage::Breaking)
	{
		const float FadeTime = Elapsed - BreakTime;
		for (UMaterialInstanceDynamic* Material : RockMaterials) { if (Material) { Material->SetScalarParameterValue(TEXT("T"), FadeTime); } }
		if (FadeTime >= 4.95f) { FinishDeliveredRock(); }
	}
}

void AMordenTutorialRockfall::UpdateHopEffect()
{
	//[튀는 먼지] 실제 본이 바닥에서 떨어졌다가 다시 닿을 때만 발생시킨다.
	if (!HopEffect) { return; }
	const FVector Center = RockVisual->GetBoneLocation(TEXT("rock"));
	FHitResult Ground;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(RockfallHop), false, this);
	if (!GetWorld()->LineTraceSingleByChannel(Ground, Center, Center - FVector::UpVector * 240.f, ECC_Pawn, Params)
		|| Cast<APawn>(Ground.GetActor()) || Ground.ImpactNormal.Z < 0.5f)
	{
		bWasGrounded = false;
		return;
	}
	const float SurfaceDistance = (Center.Z - Ground.ImpactPoint.Z) * Ground.ImpactNormal.Z;
	if (SurfaceDistance > 85.f) { bWasGrounded = false; }
	else if (!bWasGrounded && SurfaceDistance <= 68.f)
	{
		bWasGrounded = true;
		SpawnRockEffect(this, HopEffect, Ground.ImpactPoint);
	}
}

void AMordenTutorialRockfall::BreakDeliveredRock()
{
	RockStage = EMordenRockfallStage::Breaking;
	if (RollingAudio.IsValid()) { RollingAudio->Stop(); RollingAudio.Reset(); }
	SpawnRockEffect(this, BreakEffect, BreakPoint);
	if (BreakSound) { UGameplayStatics::PlaySoundAtLocation(this, BreakSound, BreakPoint); }
}

void AMordenTutorialRockfall::FinishDeliveredRock()
{
	RockStage = EMordenRockfallStage::Finished;
	RockVisual->Stop();
	RockVisual->SetHiddenInGame(true);
	RockVisual->SetComponentTickEnabled(false);
	SetActorTickEnabled(false);
}

void AMordenTutorialRockfall::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorldTimerManager().ClearTimer(ImpactTimerHandle);
	if (WarningFX.IsValid()) { WarningFX->DeactivateImmediate(); }
	if (RollingAudio.IsValid()) { RollingAudio->Stop(); }
	Super::EndPlay(EndPlayReason);
}

void AMordenTutorialRockfall::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (DeliveredRockIndex > 0)
	{
		TickDeliveredRock(DeltaTime);
		return;
	}
	Elapsed += DeltaTime;
	const float Remaining = WarningDuration - Elapsed;
	if (Remaining > FallSeconds) { return; }
	if (WarningFX.IsValid())
	{
		WarningFX->DeactivateImmediate();
		WarningFX.Reset();
	}
	if (Boulder.IsValid())
	{
		const float Alpha = FMath::Clamp(1.f - Remaining / FallSeconds, 0.f, 1.f);
		Boulder->SetWorldLocation(FMath::Lerp(DropStart, DropEnd, Alpha * Alpha));
	}
	if (Remaining <= 0.f)
	{
		SetActorTickEnabled(false);
		HandleRockfallImpact();
	}
}

void AMordenTutorialRockfall::OnTriggerBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex,
	bool bFromSweep, const FHitResult& SweepResult)
{
	//[낙석 발동 조건] 플레이어가 처음 들어왔을 때만 발동한다.
	const AProject_MordenCharacter* Player = Cast<AProject_MordenCharacter>(OtherActor);
	if (bHasTriggered || !IsValid(Player) || !Player->IsPlayerControlled())
	{
		return;
	}

	//[낙석 발동 기록] 다시 들어와도 발동하지 않도록 기록한다.
	bHasTriggered = true;
	RockStage = EMordenRockfallStage::Falling;

	if (DeliveredRockIndex > 0)
	{
		RockVisual->SetHiddenInGame(false);
		RockVisual->SetComponentTickEnabled(true);
		RockVisual->SetPosition(0.f, false);
		Elapsed = 0.f;
		if (FallSound) { UGameplayStatics::PlaySound2D(this, FallSound); }
		SetActorTickEnabled(true);
		return;
	}

	//[낙석 예고 표시] 착지 판정 범위를 예고 시간 동안 노란색으로 표시한다.
	if (ActorHasTag(TEXT("MordenBoulder")))
	{
		auto* FX = LoadObject<UNiagaraSystem>(nullptr, TEXT("/Game/ProjectMorden/VFX/Env/Rockfall/NS_Env_Rockfall_Warn_v06.NS_Env_Rockfall_Warn_v06"));
		if (FX) { WarningFX = UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, FX, ImpactPoint); }
		if (WarningSound.IsValid()) { WarningSound->Play(); }
		if (Boulder.IsValid())
		{
			SetActorTickEnabled(true);
			return;
		}
	}

	//[낙석 착지 예약] 예고 시간이 지나면 착지 처리를 한 번 실행한다.
	GetWorldTimerManager().SetTimer(
		ImpactTimerHandle,
		this,
		&AMordenTutorialRockfall::HandleRockfallImpact,
		FMath::Max(WarningDuration, 0.01f),
		false);
}

void AMordenTutorialRockfall::HandleRockfallImpact()
{
	if (RockStage != EMordenRockfallStage::Falling) { return; }
	if (DeliveredRockIndex > 0)
	{
		RockStage = EMordenRockfallStage::Rolling;
		SpawnRockEffect(this, LandEffect, ImpactPoint);
		if (RollSound)
		{
			RollingAudio = UGameplayStatics::SpawnSoundAttached(RollSound, RockVisual, TEXT("rock"),
				FVector::ZeroVector, EAttachLocation::KeepRelativeOffset, true);
		}
	}
	else
	{
		RockStage = EMordenRockfallStage::Finished;
		if (ActorHasTag(TEXT("MordenBoulder")))
		{
			auto* FX = LoadObject<UNiagaraSystem>(nullptr, TEXT("/Game/ProjectMorden/VFX/Env/Rockfall/NS_Env_Rockfall_Impact_v07.NS_Env_Rockfall_Impact_v07"));
			SpawnRockEffect(this, FX, ImpactPoint);
			if (ImpactSound.IsValid()) { ImpactSound->Play(); }
		}
	}
	if (Boulder.IsValid())
	{
		Boulder->GetOwner()->Destroy();
		Boulder.Reset();
	}
	//[낙석 착지 범위] 착지 지점 주변에서 플레이어 캐릭터 후보를 찾는다.
	const TArray<TEnumAsByte<EObjectTypeQuery>> ObjectTypes = {UEngineTypes::ConvertToObjectType(ECC_Pawn)};
	TArray<AActor*> OverlappingActors;
	UKismetSystemLibrary::SphereOverlapActors(this, ImpactPoint, ImpactRadius, ObjectTypes, AProject_MordenCharacter::StaticClass(), {}, OverlappingActors);

	//[낙석 피격 적용] 착지 순간 범위 안에 있는 플레이어에게 피격 반응을 요청한다.
	for (AActor* Actor : OverlappingActors)
	{
		AProject_MordenCharacter* Player = Cast<AProject_MordenCharacter>(Actor);
		if (IsValid(Player) && Player->IsPlayerControlled())
		{
			Player->ReactToTutorialRockfall();
		}
	}
}