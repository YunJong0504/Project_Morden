// Fill out your copyright notice in the Description page of Project Settings.


#include "MordenBossCharacter.h"
#include "Engine/Engine.h"
#include "Components/CapsuleComponent.h"

// Sets default values
AMordenBossCharacter::AMordenBossCharacter()
{
 	// Set this character to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

    //[보스 피격 충돌] 검의 Visibility 검사에 캡슐이 감지되도록 설정한다.
    GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
}

// Called when the game starts or when spawned
void AMordenBossCharacter::BeginPlay()
{
	//[보스 체력 초기화] 최대 체력을 보정하고 시작 체력으로 설정한다.
	MaxHealth = FMath::Max(MaxHealth, 1.f);
	CurrentHealth = MaxHealth;

	Super::BeginPlay();
	
}

// Called every frame
void AMordenBossCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

// Called to bind functionality to input
void AMordenBossCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

}

float AMordenBossCharacter::TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
    //[피해 조건] 사망했거나 유효한 양수 피해가 아니면 무시한다.
    if (bIsDead || CurrentHealth <= 0.f || !FMath::IsFinite(DamageAmount) || DamageAmount <= 0.f)
    {
        return 0.f;
    }

    //[보스 체력 감소] 남은 체력을 초과하지 않는 만큼 차감한다.
    const float AppliedDamage = FMath::Min(DamageAmount, CurrentHealth);
    CurrentHealth -= AppliedDamage;

    //[보스 사망 판정] 피해 이벤트를 알리기 전에 사망 여부를 기록한다.
    if (CurrentHealth <= 0.f)
    {
        bIsDead = true;
    }

    //[피해 알림] 부모의 기본 피해 처리와 블루프린트 이벤트를 실행한다.
    Super::TakeDamage(AppliedDamage, DamageEvent, EventInstigator, DamageCauser);

    //[보스 체력 확인] 개발 테스트용으로 남은 체력과 사망 여부를 표시한다.
    if (GEngine)
    {
        GEngine->AddOnScreenDebugMessage(-1, 2.f, FColor::Yellow, FString::Printf(TEXT("보스 체력: %.0f / 사망: %s"), CurrentHealth, bIsDead ? TEXT("참") : TEXT("거짓")));
    }

    //[피해 결과] 실제로 차감한 피해량을 반환한다.
    return AppliedDamage;
}