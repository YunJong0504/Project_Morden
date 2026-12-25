// Fill out your copyright notice in the Description page of Project Settings.


#include "MordenTutorialVine.h"
#include "Components/StaticMeshComponent.h"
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