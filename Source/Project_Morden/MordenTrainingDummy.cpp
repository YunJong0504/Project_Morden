// Fill out your copyright notice in the Description page of Project Settings.


#include "MordenTrainingDummy.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"

// Sets default values
AMordenTrainingDummy::AMordenTrainingDummy()
{
 	//[허수아비 갱신] 매 프레임 실행할 기능이 없으므로 Tick을 끈다.
	PrimaryActorTick.bCanEverTick = false;

	//[허수아비 외형] 메시 컴포넌트를 만들고 액터의 기준으로 사용한다.
	DummyMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("DummyMesh"));
	SetRootComponent(DummyMesh);

	//[허수아비 충돌] 검의 Visibility 검사에 감지되도록 설정한다.
	DummyMesh->SetCollisionProfileName(TEXT("BlockAll"));
}

// Called when the game starts or when spawned
void AMordenTrainingDummy::BeginPlay()
{
	//[허수아비 체력 초기화] 최대 체력을 보정하고 시작 체력으로 설정한다.
	MaxHealth = FMath::Max(MaxHealth, 1.f);
	CurrentHealth = MaxHealth;

	Super::BeginPlay();
	
}

// Called every frame
void AMordenTrainingDummy::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

float AMordenTrainingDummy::TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	//[피해 조건] 이미 체력이 없거나 양수 피해가 아니면 무시한다.
	if (CurrentHealth <= 0.f || !FMath::IsFinite(DamageAmount) || DamageAmount <= 0.f)
	{
		return 0.f;
	}

	//[피해 처리] 남은 체력을 초과하지 않는 만큼만 차감한다.
	const float AppliedDamage = FMath::Min(DamageAmount, CurrentHealth);
	CurrentHealth -= AppliedDamage;

	//[피해 알림] 부모의 기본 피해 처리와 블루프린트 이벤트를 실행한다.
	Super::TakeDamage(AppliedDamage, DamageEvent, EventInstigator, DamageCauser);

	//[체력 확인] 피해를 받은 뒤 남은 체력을 화면에 표시한다.
	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(-1, 2.f, FColor::Green, FString::Printf(TEXT("허수아비 체력: %.0f"), CurrentHealth));
	}

	//[허수아비 사망] 체력이 소진되면 테스트용 액터를 제거한다.
	if (CurrentHealth <= 0.f)
	{
		Destroy();
	}

	//[피해 결과] 실제로 차감한 피해량을 반환한다.
	return AppliedDamage;
}