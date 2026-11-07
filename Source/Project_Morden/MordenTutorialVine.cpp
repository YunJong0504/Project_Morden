// Fill out your copyright notice in the Description page of Project Settings.


#include "MordenTutorialVine.h"
#include "Components/StaticMeshComponent.h"
#include "Project_MordenCharacter.h"

// Sets default values
AMordenTutorialVine::AMordenTutorialVine()
{
 	//[넝쿨 갱신] 매 프레임 실행할 기능이 없으므로 Tick을 끈다.
	PrimaryActorTick.bCanEverTick = false;

	//[넝쿨 메시 생성] 메시를 만들고 액터의 루트로 지정한다.
	VineMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("VineMesh"));
	SetRootComponent(VineMesh);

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

	//[넝쿨 제거] 두 번째 적중에서 충돌을 끄고 액터를 제거한다.
	if (RemainingHits == 0)
	{
		SetActorEnableCollision(false);
		Destroy();
	}

	return DamageAmount;
}