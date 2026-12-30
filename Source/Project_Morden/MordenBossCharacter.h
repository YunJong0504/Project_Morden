// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "TimerManager.h"
#include "MordenBossCharacter.generated.h"

class UAnimMontage;
class AProject_MordenCharacter;
class USceneComponent;
class UNiagaraComponent;
class UMaterialInstanceDynamic;

//[보스 돌진 단계] 예고부터 회수까지의 진행 상태를 구분한다.
UENUM(BlueprintType)
enum class EMordenDashState : uint8
{
	None,      // 돌진을 진행하지 않는 상태
	Telegraph, // 돌진 예고
	Waiting,   // 예고 후 돌진 직전 대기
	Dashing,   // 시작할 때 정한 방향으로 돌진
	Recovery   // 돌진 종료 후 회수
};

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

	//[보스 돌진 시작] 행동 가능 여부를 확인하고 돌진 예고를 시작한다.
	UFUNCTION(BlueprintCallable, Category="Combat|Dash")
	void StartDash();

	//[보스 공격 판정] 공격 중이며 살아 있을 때만 판정 구간을 활성화한다.
	UFUNCTION(BlueprintCallable, Category="Combat")
	void SetAttackWindowActive(bool bActive);

	//[보스 검 판정 위치 연결] 블루프린트에서 검의 시작점과 끝점을 전달받는다.
	UFUNCTION(BlueprintCallable, Category="Combat|Trace")
	void SetSwordTraceComponents(USceneComponent* StartComponent, USceneComponent* EndComponent);

	//[보스 패링 반응] 패링 성공 시 현재 공격을 중단하고 반응 상태로 전환한다.
	void ReactToParry(AProject_MordenCharacter* Player);

	//[강화 찌르기 피격 반응] 강화 공격을 맞으면 전용 반응을 시작한다.
	void ReactToEmpoweredThrust();

	//[패링 반응 조회] 살아 있는 보스가 패링 반응 중인지 반환한다.
	UFUNCTION(BlueprintPure, Category="Combat|Parry")
	bool IsParryReactionActive() const;

	//[패링 히트스톱 시작] 패링 반응 중 이동·행동·애니메이션을 잠시 멈춘다.
	void StartParryHitStop();

	//[패링 히트스톱 종료] 정지 전 애니메이션 상태를 복원한다.
	void FinishParryHitStop();

	//[보스 피해] 전달된 피해를 받아 현재 체력을 감소시킨다.
	virtual float TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;

protected:
	//[전투 연출] 예고와 돌진 효과는 상태가 끝나면 바로 정리한다.
	UPROPERTY(Transient, BlueprintReadOnly, Category="Combat|Effects")
	TObjectPtr<UNiagaraComponent> DashTelegraphEffect;
	UPROPERTY(Transient, BlueprintReadOnly, Category="Combat|Effects")
	TObjectPtr<UNiagaraComponent> DashTrailEffect;
	bool bTelegraphEffectStarted = false;
	void StartDashTelegraphEffect();
	void StopDashEffects();

	//[보스 사망 연출] 사망 동작 2.9초부터 원본 재질의 사라짐 버전으로 전환한다.
	UPROPERTY(Transient, BlueprintReadOnly, Category="Combat|Effects")
	float DeathDissolveProgress = 0.f;
	float DeathDissolveElapsed = -1.f;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInstanceDynamic>> DeathDissolveMaterials;
	UPROPERTY(Transient, BlueprintReadOnly, Category="Combat|Effects")
	TObjectPtr<UNiagaraComponent> DeathAshEffect;
	void BeginDeathDissolve();
	void UpdateDeathDissolve(float DeltaTime);
	//[보스 히트스톱 상태] 패링 성공 후 잠시 멈춰 있는지 기록한다.
	bool bIsParryHitStopActive = false;

	//[보스 애니메이션 상태 보관] 히트스톱 종료 시 기존 정지 여부를 복원한다.
	bool bSavedPauseAnimsBeforeHitStop = false;

	//[보스 검 판정 시작점] 블루프린트에서 연결받을 칼날 시작 위치.
	UPROPERTY(Transient)
	USceneComponent* SwordTraceStartComponent = nullptr;

	//[보스 검 판정 끝점] 블루프린트에서 연결받을 칼날 끝 위치.
	UPROPERTY(Transient)
	USceneComponent* SwordTraceEndComponent = nullptr;

	//[현재 돌진 단계] 평타·접근과 돌진이 동시에 실행되지 않도록 상태를 기록한다.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Combat|Dash")
	EMordenDashState CurrentDashState = EMordenDashState::None;

	//[돌진 예고 시간] 신규 예고 클립 길이에 맞춘 시험값.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Combat|Dash", meta=(ClampMin="0.0", UIMin="0.01"))
	float DashTelegraphDuration = 2.75f;

	//[돌진 직전 대기] 예고가 끝난 뒤 실제 돌진 전까지 기다릴 임시 시간.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Combat|Dash", meta=(ClampMin="0.01", UIMin="0.01"))
	float DashWaitDuration = 0.15f;

	//[돌진 단계 남은 시간] 현재 단계가 끝날 때까지 남은 시간을 기록한다.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Combat|Dash")
	float DashStateTimeRemaining = 0.f;

	//[돌진 방향] 실제 돌진 시작 시 방향을 저장하고 돌진 중에는 유지한다.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Combat|Dash")
	FVector DashDirection = FVector::ZeroVector;

	//[돌진 속도] 달리기 끝의 속도. 마지막 일격은 거리표를 따른다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Combat|Dash", meta=(ClampMin="1.0", UIMin="1.0"))
	float DashSpeed = 1000.f;

	//[돌진 지속 시간] 달리기 0.4초와 일격 0.883초를 합친 시간.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Combat|Dash", meta=(ClampMin="0.01", UIMin="0.01"))
	float DashDuration = 1.283f;

	//[전체 돌진 거리] 마지막 일격 566.7cm를 포함한 목표 거리.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Combat|Dash", meta=(ClampMin="766.7"))
	float DashDistance = 920.f;

	void ApplyDashStep(float DeltaTime);

	//[돌진 회수 시간] 돌진 종료 후 움직이지 않고 회수하는 임시 시간.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Combat|Dash", meta=(ClampMin="0.01", UIMin="0.01"))
	float DashRecoveryDuration = 0.8f;

	//[돌진 재사용 대기] 회수 종료 후 다음 돌진까지 기다리는 시간.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Combat|Dash", meta=(ClampMin="0.0", UIMin="0.0"))
	float DashCooldown = 10.f;

	//[돌진 재사용 가능 시각] 초기값 0으로 첫 돌진은 즉시 허용한다.
	float NextDashAvailableTime = 0.f;

	//[돌진 피해량] 돌진 판정에 맞은 플레이어에게 전달할 임시 피해량.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Combat|Dash", meta=(ClampMin="0.0", UIMin="0.0"))
	float DashDamage = 30.f;

	//[돌진 판정 반경] 보스 몸 중심의 이동 경로에 사용할 임시 구 판정 반경.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Combat|Dash", meta=(ClampMin="1.0", UIMin="1.0"))
	float DashTraceRadius = 70.f;

	//[이전 돌진 판정 위치] 빠른 이동 중 지나간 구간도 검사하도록 위치를 기록한다.
	UPROPERTY(Transient)
	FVector PreviousDashTraceLocation = FVector::ZeroVector;

	//[돌진 전 보행 속도] 돌진 종료·중단 시 기존 이동 속도로 복원한다.
	UPROPERTY(Transient)
	float SavedWalkSpeedBeforeDash = 0.f;

	//[보스 추적 대상] 접근과 공격 판단에 사용할 플레이어를 기록한다.
	UPROPERTY(Transient)
	TWeakObjectPtr<AProject_MordenCharacter> TargetPlayer;

	//[보스 접근 거리] 플레이어와의 수평 거리가 이 값 이하면 접근을 멈춘다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Combat|AI", meta=(ClampMin="0.0", UIMin="0.0"))
	float ApproachStopDistance = 150.f;

	//[보스 회전 속도] 플레이어를 향해 초당 회전할 최대 각도.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Combat|AI", meta=(ClampMin="0.0", UIMin="0.0"))
	float TurnSpeed = 160.f;

	//[보스 평타 거리] 플레이어가 이 수평 거리 안에 있을 때 평타를 시작한다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Combat|AI", meta=(ClampMin="0.0", UIMin="0.0"))
	float AttackStartDistance = 150.f;

	//[보스 평타 시작 각도] 정면에서 좌우 이 각도 안에 있을 때 공격한다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Combat|AI", meta=(ClampMin="0.0", ClampMax="180.0", UIMin="0.0", UIMax="180.0"))
	float AttackStartAngle = 30.f;

	//[보스 공격 대기] 공격 동작 종료 후 다음 공격까지 기다릴 임시 시간.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Combat|AI", meta=(ClampMin="0.01", UIMin="0.01"))
	float AttackWaitDuration = 1.f;

	//[보스 남은 대기] 공격 종료 후 남은 시간을 기록하며, 0이면 다음 공격을 허용한다.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Combat|AI")
	float AttackWaitRemaining = 0.f;

	//[평타 거리 확보] 후퇴 중에만 남은 시간을 유지한다.
	float RetreatRemaining = 0.f;
	void PlayBasicAttack();

	//[보스 체력] 임시 전투 테스트에 사용할 최대 체력.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Combat", meta=(ClampMin="1.0", UIMin="1.0"))
	float MaxHealth = 300.f;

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

	//[강화 찌르기 피격 동작] 강화 찌르기에 맞았을 때 재생할 몽타주.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Combat|HitReact")
	UAnimMontage* EmpoweredHitReactMontage = nullptr;

	//[보스 공격 상태] 공격 재생 중 중복 공격을 막는다.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Combat")
	bool bIsAttacking = false;

	//[보스 패링 반응] 패링당한 뒤 반응 중인지 기록하고 새 공격을 막는다.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat|Parry")
	bool bIsParryReacting = false;

	//[강화 피격 반응 상태] 반응 중 접근·회전·새 공격을 막는다.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Combat|HitReact")
	bool bIsEmpoweredHitReacting = false;

	//[패링 성공 플레이어] 반응 종료 시 강화 기회를 회수할 대상을 기록한다.
	UPROPERTY(Transient)
	TWeakObjectPtr<AProject_MordenCharacter> ParryingPlayer;

	//[패링 반응 종료] 반응 상태를 정리한다.
	void FinishParryReaction();

	//[패링 반응 동작 종료] 몽타주가 끝나거나 중단되면 반응 상태를 정리한다.
	void OnParryReactMontageEnded(UAnimMontage* Montage, bool bInterrupted);

	//[강화 피격 반응 종료] 반응 상태를 정리하고 다음 행동 대기를 시작한다.
	void FinishEmpoweredHitReaction();

	//[강화 피격 동작 종료] 몽타주 종료·중단 시 반응을 정리한다.
	void OnEmpoweredHitReactMontageEnded(UAnimMontage* Montage, bool bInterrupted);

	//[보스 공격 판정] 몽타주의 공격 구간에서만 피해 검사를 허용한다.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Combat")
	bool bIsAttackWindowActive = false;

	//[임시 보스 피해] 공격이 맞았을 때 전달할 테스트용 피해량.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Combat", meta=(ClampMin="0.0", UIMin="0.0"))
	float AttackDamage = 30.f;

	//[공격 중복 방지] 이번 공격에서 이미 맞힘 대상을 기록한다.
	UPROPERTY(Transient)
	TSet<TWeakObjectPtr<AActor>> HitActorsThisAttack;

	//[보스 공격 종료] 공격 몽타주가 끝나거나 중단되면 공격 상태를 정리한다.
	void OnAttackMontageEnded(UAnimMontage* Montage, bool bInterrupted);

	//[보스 공격 검사] 활성 구간에 칼날 시작점부터 끝점까지 검사한다.
	void UpdateAttackTrace();

	//[보스 접근 갱신] 행동 상태와 거리를 확인해 플레이어에게 접근한다.
	void UpdateApproach(float DeltaTime);

	//[보스 자동 평타] 대기 시간을 갱신하고 거리와 상태에 따라 공격을 시작한다.
	void UpdateAutoAttack(float DeltaTime);

	//[보스 자동 돌진] 행동 상태와 쿨타임을 확인해 돌진을 시작한다.
	void UpdateAutoDash();

	//[보스 돌진 갱신] 남은 시간에 따라 돌진 단계를 진행한다.
	void UpdateDash(float DeltaTime);

	//[돌진 피해 검사] 이전 위치부터 현재 위치까지 검사하고 패링 없이 피해를 전달한다.
	void UpdateDashTrace();

	//[보스 돌진 정리] 이동을 멈추고 기존 속도와 기본 돌진 상태를 복원한다.
	void FinishDash();

	// Called when the game starts or when spawned
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

	// Called to bind functionality to input
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

};
