// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "TimerManager.h"
#include "MordenBossCharacter.generated.h"

class UAnimMontage;
class AProject_MordenCharacter;

UCLASS()
class PROJECT_MORDEN_API AMordenBossCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	// Sets default values for this character's properties
	AMordenBossCharacter();

	//[보스 공격 시작] 사망·중복 공격을 검사한 뒤 평타 몽타주를 재생한다.
	UFUNCTION(BlueprintCallable, Category="Combat")
	void StartAttack();

	//[보스 공격 판정] 공격 중이며 살아 있을 때만 판정 구간을 활성화한다.
	UFUNCTION(BlueprintCallable, Category="Combat")
	void SetAttackWindowActive(bool bActive);

	//[보스 패링 반응] 패링 성공 시 현재 공격을 중단하고 반응 상태로 전환한다.
	void ReactToParry(AProject_MordenCharacter* Player);

	//[패링 반응 조회] 살아 있는 보스가 패링 반응 중인지 반환한다.
	UFUNCTION(BlueprintPure, Category="Combat|Parry")
	bool IsParryReactionActive() const;

	//[보스 피해] 전달된 피해를 받아 현재 체력을 감소시킨다.
	virtual float TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;

protected:
	//[보스 추적 대상] 접근과 공격 판단에 사용할 플레이어를 기록한다.
	UPROPERTY(Transient)
	TWeakObjectPtr<AProject_MordenCharacter> TargetPlayer;

	//[보스 접근 거리] 플레이어와의 수평 거리가 이 값 이하면 접근을 멈춘다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Combat|AI", meta=(ClampMin="0.0", UIMin="0.0"))
	float ApproachStopDistance = 150.f;

	//[보스 평타 거리] 플레이어가 이 수평 거리 안에 있을 때 평타를 시작한다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Combat|AI", meta=(ClampMin="0.0", UIMin="0.0"))
	float AttackStartDistance = 150.f;

	//[보스 공격 대기] 공격 동작 종료 후 다음 공격까지 기다릴 임시 시간.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Combat|AI", meta=(ClampMin="0.01", UIMin="0.01"))
	float AttackWaitDuration = 0.6f;

	//[보스 남은 대기] 공격 종료 후 남은 시간을 기록하며, 0이면 다음 공격을 허용한다.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Combat|AI")
	float AttackWaitRemaining = 0.f;

	//[보스 체력] 임시 전투 테스트에 사용할 최대 체력.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Combat", meta=(ClampMin="1.0", UIMin="1.0"))
	float MaxHealth = 100.f;

	//[보스 체력] 피해를 받은 뒤 남아 있는 현재 체력
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Combat")
	float CurrentHealth = 0.f;

	//[보스 사망 상태] 체력이 소진된 뒤 공격과 추가 피해 처리를 막는 기준.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Combat")
	bool bIsDead = false;

	//[임시 보스 공격] 제자리 평타 재생 시험에 사용할 몽타주.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Combat|Animation")
	UAnimMontage* AttackMontage = nullptr;

	//[임시 패링 반응 동작] 패링당했을 때 재생할 몽타주.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Combat|Parry")
	UAnimMontage* ParryReactMontage = nullptr;

	//[보스 공격 상태] 공격 재생 중 중복 공격을 막는다.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Combat")
	bool bIsAttacking = false;

	//[보스 패링 반응] 패링당한 뒤 반응 중인지 기록하고 새 공격을 막는다.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat|Parry")
	bool bIsParryReacting = false;

	//[패링 성공 플레이어] 반응 종료 시 강화 기회를 회수할 대상을 기록한다.
	UPROPERTY(Transient)
	TWeakObjectPtr<AProject_MordenCharacter> ParryingPlayer;

	//[패링 반응 종료] 반응 상태를 정리한다.
	void FinishParryReaction();

	//[패링 반응 동작 종료] 몽타주가 끝나거나 중단되면 반응 상태를 정리한다.
	void OnParryReactMontageEnded(UAnimMontage* Montage, bool bInterrupted);

	//[보스 공격 판정] 몽타주의 공격 구간에서만 피해 검사를 허용한다.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Combat")
	bool bIsAttackWindowActive = false;

	//[임시 보스 피해] 공격이 맞았을 때 전달할 테스트용 피해량.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Combat", meta=(ClampMin="0.0", UIMin="0.0"))
	float AttackDamage = 20.f;

	//[공격 중복 방지] 이번 공격에서 이미 맞힘 대상을 기록한다.
	UPROPERTY(Transient)
	TSet<TWeakObjectPtr<AActor>> HitActorsThisAttack;

	//[보스 공격 종료] 공격 몽타주가 끝나거나 중단되면 공격 상태를 정리한다.
	void OnAttackMontageEnded(UAnimMontage* Montage, bool bInterrupted);

	//[보스 공격 검사] 활성 구간에 임시 주먹의 충돌을 검사한다.
	void UpdateAttackTrace();

	//[보스 접근 갱신] 행동 상태와 거리를 확인해 플레이어에게 접근한다.
	void UpdateApproach();

	//[보스 자동 평타] 대기 시간을 갱신하고 거리와 상태에 따라 공격을 시작한다.
	void UpdateAutoAttack(float DeltaTime);

	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

	// Called to bind functionality to input
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

};
