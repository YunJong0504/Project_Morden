// Fill out your copyright notice in the Description page of Project Settings.


#include "MordenTutorialVine.h"
#include "Components/StaticMeshComponent.h"
#include "Components/AudioComponent.h"
#include "Animation/AnimSequence.h"
#include "Components/SkeletalMeshComponent.h"
#include "EngineUtils.h"
#include "NiagaraSystem.h"
#include "NiagaraFunctionLibrary.h"
#include "Sound/AmbientSound.h"
#include "MordenAudio.h"
#include "Project_MordenCharacter.h"
#include "Project_MordenGameMode.h"

// Sets default values
AMordenTutorialVine::AMordenTutorialVine()
{
	//[넝쿨 갱신] 쓰러지는 동안에만 Tick을 실행하도록 시작 시에는 꺼둔다.
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	//[넝쿨 메시 생성] 메시를 만들고 액터의 루트로 지정한다.
	VineMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("VineMesh"));
	SetRootComponent(VineMesh);

	//[넝쿨 이동성] 플레이 중 쓰러지느 회전을 적용할 수 있게 한다.
	VineMesh->SetMobility(EComponentMobility::Movable);

	//[넝쿨 충돌] 통행을 막고 검의 Visibility 검사에 감지되도록 설정한다.
	VineMesh->SetCollisionProfileName(TEXT("BlockAll"));
}

// Called when the game starts or when spawned
void AMordenTutorialVine::BeginPlay()
{
	Super::BeginPlay();
	if (ActorHasTag(TEXT("MordenVineGate")))
	{
		//[전달본 넝쿨] 겹친 원본 문 대신 게임플레이 레벨의 충돌체 하나만 사용한다.
		for (TActorIterator<AActor> It(GetWorld()); It; ++It)
		{
			if (*It == this || (It->GetActorLocation() - FVector(-3265,0,0)).Size2D() > 50) { continue; }
			FVector Origin, Extent;
			It->GetActorBounds(false, Origin, Extent);
			if (Extent.Y < 230 || Extent.Y > 290 || Extent.Z < 330 || Extent.Z > 390) { continue; }
			if (auto* Visual = It->FindComponentByClass<USkeletalMeshComponent>())
			{
				GateVisual = Visual;
				Visual->SetAnimationMode(EAnimationMode::AnimationSingleNode);
				Visual->SetAnimation(LoadObject<UAnimSequence>(nullptr, TEXT("/Game/ProjectMorden/Tutorial/Vine/A_Vine_Hit1_v09.A_Vine_Hit1_v09")));
				Visual->SetPosition(0.f);
				Visual->Stop();
			}
			It->SetActorEnableCollision(false);
		}
	}
	
}

// Called every frame
void AMordenTutorialVine::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	//[넝쿨 쓰러짐 조건] 두 번째 적중 이후에만 회전을 갱신한다.
	if (RemainingHits > 0)
	{
		return;
	}

	//[넝쿨 쓰러짐 회전] 시작 방향을 기준으로 로컬 Y축을 따라 90도까지 기울인다.
	FallElapsedTime += DeltaTime;
	const float Duration = FMath::Max(FallDuration, 0.01f);
	const float Progress = FMath::Clamp(FallElapsedTime / Duration, 0.f, 1.f);
	const float Angle = FMath::DegreesToRadians(90.f * Progress * Progress);
	const FQuat LocalFallRotation(FVector::RightVector, Angle);
	SetActorRotation(FallStartRotation * LocalFallRotation);

	//[넝쿨 제거] 쓰러짐 시간이 끝나면 액터를 제거한다.
	if (Progress >= 1.f)
	{
		Destroy();
	}
}

float AMordenTutorialVine::TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	//[넝쿨 피격 조건] 플레이어가 가한 유효한 피해만 받는다.
	if (RemainingHits <= 0 || !FMath::IsFinite(DamageAmount) || DamageAmount <= 0.f || !IsValid(Cast<AProject_MordenCharacter>(DamageCauser)))
	{
		return 0.f;
	}

	//[넝쿨 적중 처리] 피해량과 관계없이 적중 한 번을 기록한다.
	--RemainingHits;
	//[타격·절단음] 확정된 두 타격 중 실제로 인정된 적중에서만 한 번 재생한다.
	const TCHAR* SoundName = RemainingHits ? TEXT("SFX_Temp_B3_VineHit_01") : TEXT("SFX_Temp_B4_VineCut_01");
	UAudioComponent* GateAudio = nullptr;
	//[배치 음원 조회] 하위 레벨이 로드된 실제 적중 시점에 맵 음원을 찾는다.
	for (TActorIterator<AAmbientSound> It(GetWorld()); It; ++It)
	{
		if (FVector::Dist2D(It->GetActorLocation(), GetActorLocation()) > 200.f) { continue; }
		UAudioComponent* Audio = It->GetAudioComponent();
		if (Audio && Audio->Sound && Audio->Sound->GetFName() == FName(SoundName))
		{
			GateAudio = Audio;
			break;
		}
	}
	if (GateAudio) { GateAudio->Play(); }
	else { MordenAudio::At(this, SoundName, GetActorLocation()); }
	if (GateVisual.IsValid())
	{
		const TCHAR* Clip = RemainingHits ? TEXT("/Game/ProjectMorden/Tutorial/Vine/A_Vine_Hit1_v09.A_Vine_Hit1_v09")
			: TEXT("/Game/ProjectMorden/Tutorial/Vine/A_Vine_Cut_v09.A_Vine_Cut_v09");
		GateVisual->PlayAnimation(LoadObject<UAnimSequence>(nullptr, Clip), false);
		auto* FX = LoadObject<UNiagaraSystem>(nullptr, RemainingHits
			? TEXT("/Game/ProjectMorden/VFX/Env/Vine/NS_Env_Vine_Hit_v02.NS_Env_Vine_Hit_v02")
			: TEXT("/Game/ProjectMorden/VFX/Env/Vine/NS_Env_Vine_Burst_v02.NS_Env_Vine_Burst_v02"));
		if (FX) { UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, FX, GetActorLocation() - FVector(0,0,250)); }
	}
	Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);

	//[넝쿨 쓰러짐 시작] 두 번째 적중에서 충돌을 끄고 쓰러짐을 시작한다.
	if (RemainingHits == 0)
	{
		SetActorEnableCollision(false);
		//[공격 안내 완료] 실제로 통행이 열리는 순간에만 알린다.
		if (auto* Mode = GetWorld()->GetAuthGameMode<AProject_MordenGameMode>())
		{
			Mode->CompleteLesson(EMordenLesson::Attack);
		}
		FallStartRotation = GetActorQuat();
		FallElapsedTime = 0.f;
		SetActorTickEnabled(true);
	}

	return DamageAmount;
}
