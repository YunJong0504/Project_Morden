// Fill out your copyright notice in the Description page of Project Settings.


#include "MordenBossCharacter.h"
#include "Engine/Engine.h"
#include "Components/CapsuleComponent.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Components/SkeletalMeshComponent.h"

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

        //[사망 판정 정리] 몽타주 종료 신호보다 먼저 공격 판정을 끈다.
        bIsAttackWindowActive = false;

        //[보스 사망 공격 정리] 새 공격을 막고 재생 중인 공격도 중단한다.
		bIsAttacking = false;

        if (AttackMontage)
        {
			StopAnimMontage(AttackMontage);
        }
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

void AMordenBossCharacter::StartAttack()
{
    //[공격 조건] 사망·공격 중이거나 몽타주가 없으면 시작하지 않는다.
    if (bIsDead || bIsAttacking || !AttackMontage)
    {
        return;
    }

    //[애니메이션 확인] 메시의 애니메이션 인스턴스를 가져온다.
    UAnimInstance* AnimInstance = GetMesh() ? GetMesh()->GetAnimInstance() : nullptr;

    if (!AnimInstance)
    {
        return;
    }

    //[공격 판정 준비] 새 공격은 판정이 꺼진 상태로 시작한다.
    bIsAttackWindowActive = false;

    //[공격 재생] 재생에 실패하면 공격 상태를 복구한다.
    bIsAttacking = true;

    if (AnimInstance->Montage_Play(AttackMontage) <= 0.f)
    {
        bIsAttacking = false;
        return;
    }

    //[공격 종료 연결] 정상 종료와 중단 모두 종료 함수에서 처리한다.
    FOnMontageEnded EndDelegate;
    EndDelegate.BindUObject(this, &AMordenBossCharacter::OnAttackMontageEnded);

    AnimInstance->Montage_SetEndDelegate(EndDelegate, AttackMontage);
}

void AMordenBossCharacter::OnAttackMontageEnded(UAnimMontage* Montage, bool bInterrupted)
{
    //[공격 종료 확인] 지정한 공격 몽타주의 종료 신호만 처리한다.
    if (Montage != AttackMontage)
    {
        return;
    }

    //[공격 상태 정리] 정상 종료·중단 모두 다음 공격을 위한 상태를 정리한다.
    bIsAttacking = false;

    //[보스 판정 종료] 정상 종료·중단 모두 남아 있는 공격 판정을 끈다.
    bIsAttackWindowActive = false;
}

void AMordenBossCharacter::SetAttackWindowActive(bool bActive)
{
    //[보스 공격 판정] 공격 중이며 사망하지 않았을 대만 활성화를 허용한다.
    bIsAttackWindowActive = bActive && bIsAttacking && !bIsDead;
}