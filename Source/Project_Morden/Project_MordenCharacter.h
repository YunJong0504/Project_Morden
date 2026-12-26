// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Logging/LogMacros.h"
#include "TimerManager.h"
#include "Project_MordenCharacter.generated.h"

class USpringArmComponent;
class UCameraComponent;
class UMaterialInstanceDynamic;
class UInputAction;
class UAnimMontage;
class AMordenBossCharacter;
class USceneComponent;
struct FInputActionValue;

//[행동 상태] 캐릭터의 현재 행동을 구분한다.
UENUM(BlueprintType)
enum class EMordenActionState : uint8
{
	Idle,      // 행동 중이 아닌 기본 상태. 일반 이동도 포함한다.
	Attacking, // 일반 공격 또는 강화 찌르기
	Rolling,   // 구르기
	Parrying,  // 패링
	HitReact,  // 피격 반응
	Dead       // 사망
};

DECLARE_LOG_CATEGORY_EXTERN(LogTemplateCharacter, Log, All);

/**
 *  A simple player-controllable third person character
 *  Implements a controllable orbiting camera
 */
UCLASS(abstract)
class AProject_MordenCharacter : public ACharacter
{
	GENERATED_BODY()

	/** Camera boom positioning the camera behind the character */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	USpringArmComponent* CameraBoom;

	/** Follow camera */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	UCameraComponent* FollowCamera;
	
protected:

	/** Jump Input Action */
	UPROPERTY(EditAnywhere, Category="Input")
	UInputAction* JumpAction;

	/** Move Input Action */
	UPROPERTY(EditAnywhere, Category="Input")
	UInputAction* MoveAction;

	//[앉기 입력] C 키에 연결할 입력 액션, 블루프린트에서 IA_Crouch를 지정한다.
	UPROPERTY(EditAnywhere, Category="Input")
	UInputAction* CrouchAction;

	//[구르기 입력] 왼쪽 Shift에 연결할 입력 액션. 블루프린트에서 IA_Roll을 지정한다.
	UPROPERTY(EditAnywhere, Category="Input")
	UInputAction* RollAction;

	//[공격 입력] 왼쪽 마우스 버튼에 연결할 입력 액션.
	UPROPERTY(EditAnywhere, Category="Input")
	UInputAction* AttackAction;

	//[패링 입력] 오른쪽 마우스 버튼에 연결할 입력 액션.
	UPROPERTY(EditAnywhere, Category="Input")
	UInputAction* ParryAction;

	/** Look Input Action */
	UPROPERTY(EditAnywhere, Category="Input")
	UInputAction* LookAction;

	/** Mouse Look Input Action */
	UPROPERTY(EditAnywhere, Category="Input")
	UInputAction* MouseLookAction;

public:

	/** Constructor */
	AProject_MordenCharacter();	

	//[플레이어 피해] 전달된 피해를 받아 현재 체력을 감소시킨다.
	virtual float TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;

	//[낙석 피격] 체력을 줄이지 않고 피격 동작과 후퇴를 시작한다.
	UFUNCTION(BlueprintCallable, Category="Tutorial")
	void ReactToTutorialRockfall();

protected:

	/** Initialize input action bindings */
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

protected:

	/** Called for movement input */
	void Move(const FInputActionValue& Value);

	//[이동 입력 종료] 방향키를 놓거나 입력이 취소되면 저장된 이동 기준을 해제한다.
	void StopMove();

	/** Called for looking input */
	void Look(const FInputActionValue& Value);

	//[앉기 시작] C 키를 누르면 앉기를 요청한다.
	void StartCrouch();
	virtual void OnStartCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust) override;

	//[앉기 종료] C 키를 놓으면 일어서기를 요청한다.
	void StopCrouch();

	//[앉기 입력 유지] 행동이 끝난 뒤 다시 앉을지 판단한다.
	bool bIsCrouchInputHeld = false;

	//[기립 후 행동] 일어선 뒤 실행할 공격·패링·구르기를 저장한다.
	EMordenActionState PendingActionAfterStand = EMordenActionState::Idle;

	//[기립 후 구르기 방향] 일어서기 전 입력한 구르기 방향을 보관한다.
	FVector PendingRollDirection = FVector::ZeroVector;

	//[기립 대기] 일어서서 행동을 준비하는 중인지 기록한다.
	bool bIsStandingForAction = false;

	//[기립 대기 타이머] 일어서기 준비 시간 뒤 행동을 실행한다.
	FTimerHandle StandForActionTimerHandle;

	//[기립 후 행동 준비] 앉아 있으면 일어서기를 요청하고 행동을 예약한다.
	bool TryStandBeforeAction(EMordenActionState RequestedAction);

	//[기립 후 행동 실행] 일어섰는지 확인하고 예약한 행동을 실행한다.
	void FinishStandBeforeAction();

	//[구르기 입력 확인] 구르기 입력이 전달되는지 확인한다. 실제 구르기는 이후 구현한다.
	void StartRoll();

	//[공격 입력 확인] 실제 공격 구현 전에 입력 연결을 확인한다.
	void StartAttack();

	//[공격 종료] 몽타주가 정상 종료되거나 중단되면 공격 상태 종료를 요청한다.
	void OnAttackMontageEnded(UAnimMontage* Montage, bool bInterrupted);

	//[공격 전진] 강화 찌르기에만 전진 이동을 적용한다.
	void StartAttackMovement();

	//[공격 전진 정리] 남은 공격 전진 이동 효과를 제거한다.
	void StopAttackMovement();

	//[피격 종료] 피격 몽타주가 끝나면 피격 상태 종료를 요청한다.
	void OnHitReactMontageEnded(UAnimMontage* Montage, bool bInterrupted, uint32 Sequence);

	//[피격 재생 번호] 같은 몽타주를 연속으로 재생한 경우에도 종료 신호를 구분한다.
	uint32 HitReactSequence = 0;

	//[공통 피격 반응] 기존 행동을 정리하고 피격 동작과 후퇴를 시작한다.
	void BeginHitReaction(AActor* DamageCauser);

	//[피격 후퇴 시작] 공격자에게서 멀어지는 방향으로 밀려난다.
	void StartHitReactKnockback(AActor* DamageCauser);

	//[피격 후퇴 정리] 남은 후퇴 이동 효과를 제거한다.
	void StopHitReactKnockback();

	//[패링 입력 확인] 실제 패링 구현 전에 입력 연결을 확인한다.
	void StartParry();

public:

	/** Handles move inputs from either controls or UI interfaces */
	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoMove(float Right, float Forward);

	/** Handles look inputs from either controls or UI interfaces */
	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoLook(float Yaw, float Pitch);

	/** Handles jump pressed inputs from either controls or UI interfaces */
	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoJumpStart();

	/** Handles jump pressed inputs from either controls or UI interfaces */
	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoJumpEnd();

	//[C++ 연동 실습] 블루프린터에서 호출해 화면에 확인 문구를 표시한다.
	UFUNCTION(BlueprintCallable, Category="Learning")
	void ShowLearningMessage();

	//[자동 카메라 제어] 행동·연출 상태에 따라 자동 회전을 차단하거나 허용한다.
	UFUNCTION(BlueprintCallable, Category="Camera|Auto Follow")
	void SetAutoCameraBlocked(bool bBlocked);

	//[행동 상태 조회] 현재 캐릭터의 행동 상태를 반환한다.
	UFUNCTION(BlueprintPure, Category="Combat|Action")
	EMordenActionState GetCurrentActionState() const;
	float HealthFraction() const { return FMath::Clamp(CurrentHealth / FMath::Max(MaxHealth, 1.f), 0.f, 1.f); }

	//[행동 상태 변경] 현재 행동을 갱신하고 자동 카메라 차단 상태를 연결한다.
	UFUNCTION(BlueprintCallable, Category="Combat|Action")
	void SetActionState(EMordenActionState NewState);

	//[행동 시작 조건] 기본 상태일 때만 새로운 행동을 시작할 수 있다.
	UFUNCTION(BlueprintPure, Category="Combat|Action")
	bool CanStartAction() const;

	//[행동 종료] 현재 상태가 종료 대상과 일치할 때 기본 상태로 복귀한다.
	UFUNCTION(BlueprintCallable, Category="Combat|Action")
	void FinishAction(EMordenActionState FinishedState);

	//[임시 행동 테스트] 행동 종료 예약을 관리한다. 실제 애니메이션 연결 후 교체한다.
	FTimerHandle ActionTestTimerHandle;

	//[임시 행동 테스트] 지정한 행동의 종료를 일정 시간 뒤에 요청한다.
	void ScheduleActionTestEnd(EMordenActionState ActionState, float Duration);

	//[공격 판정] 공격 판정 구간의 활성 여부를 변경한다.
	UFUNCTION(BlueprintCallable, Category="Combat")
	void SetAttackWindowActive(bool bActive);

	//[패링 판정 제어] 패링 상태일 때만 성공 판정 구간을 활성화한다.
	UFUNCTION(BlueprintCallable, Category="Combat|Parry")
	void SetParryWindowActive(bool bActive);

	//[패링 시도] 성공 판정 구간인지 확인하고 성공하면 해당 구간을 소모한다.
	bool TryParry();

	//[강화 기회 부여] 패링 반응을 싲가한 보스에 대한 공격 기회를 한 번 부여한다.
	void GrantEmpoweredThrustOpportunity(AMordenBossCharacter* Boss);

	//[강화 기회 만료] 해당 보스가 준 기회라면 반응 종료 시 해제한다.
	void ClearEmpoweredThrustOpportunity(AMordenBossCharacter* Boss);

	//[패링 판정 종료] 성공 판정 구간만 닫고 패링 행동 상태는 유지한다.
	void CloseParryWindow();

	//[검 판정 연결] 블루프린트의 검 시작점과 끝점을 전달받는다.
	UFUNCTION(BlueprintCallable, Category="Combat")
	void SetSwordTraceComponents(USceneComponent* StartComponent, USceneComponent* EndComponent);

protected:
	//[체력 기초] 캐릭터의 최대 체력. 블루프린트 클래스 디폴트에서 조정한다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Combat", meta=(ClampMin="1.0", UIMin="1.0"))
	float MaxHealth = 90.f;

	//[체력 기초] 플레이 중 남은 체력. 시작 시 최대 체력으로 초기화한다.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Combat")
	float CurrentHealth = 0.f;

	//[행동 상태] 현재 캐릭터 행동, 기본 상태에서는 일반 이동이 가능하다.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Combat|Action")
	EMordenActionState CurrentActionState = EMordenActionState::Idle;

	//[공격 판정] 몽타주의 공격 구간에서만 피해 판정을 허용한다.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Combat")
	bool bIsAttackWindowActive = false;

	//[패링 판정] 패링 동작 중 실제로 공격을 받아낼 수 있는 구간인지 기록한다.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Combat|Parry")
	bool bIsParryWindowActive = false;

	//[강화 찌르기 기획] 보스 패링 반응 중 한 번 사용할 수 있는 공격 기회.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat|Parry")
	bool bHasEmpoweredThrustOpportunity = false;

	//[강화 기회 대상] 패링 반응 중인 보스를 기록하며 대상의 수명을 붙잡지 않는다.
	UPROPERTY(Transient)
	TWeakObjectPtr<AMordenBossCharacter> EmpoweredThrustTarget;

	//[현재 공격 강화 여부] 공격 시작 시 결정한 강화 여부를 종료까지 기록한다.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat|Parry")
	bool bIsCurrentAttackEmpowered = false;

	//[현재 강화 공격 대상] 기회를 소모한 뒤에도 이번 공격의 대상 보스를 기록한다.
	UPROPERTY(Transient)
	TWeakObjectPtr<AMordenBossCharacter> CurrentEmpoweredAttackTarget;

	//[임시 패링 판정 시간] 입력 직후 성공 판정을 허용할 테스트용 시간(초).
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Parry", meta = (ClampMin = "0.01", UIMin = "0.01"))
	float ParryWindowDuration = 0.2f;

	//[패링 히트스톱] 패링 성공 시 플레이어와 보스가 잠깐 멈추는 시간.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Combat|Parry", meta=(ClampMin="0.0", UIMin="0.0"))
	float ParryHitStopDuration = 0.05f;

	//[히트스톱 상태] 정지 중에는 이동과 행동 실행을 잠시 막는다.
	bool bIsParryHitStopActive = false;

	//[애니메이션 상태 보관] 히트스톱 전의 정지 여부를 종료 시 복원한다.
	bool bSavedPauseAnimsBeforeHitStop = false;

	//[히트스톱 종료 예약] 정해진 시간이 지나면 정지를 해제한다.
	FTimerHandle ParryHitStopTimerHandle;

	//[히트스톱 대상] 함께 멈춘 보스를 기록한다.
	TWeakObjectPtr<AMordenBossCharacter> ParryHitStopTarget;

	//[반격 예약] 튕김 전환 시점 전에 들어온 공격을 한 번만 실행한다.
	bool bQueuedRiposte = false;
	//[히트스톱 행동 예약] 정지 중 처음 입력한 행동 하나를 저장한다.
	EMordenActionState PendingActionAfterHitStop = EMordenActionState::Idle;

	//[히트스톱 이동 방향] 정지 중 방향키 입력을 월드 방향으로 기록한다.
	FVector HitStopMoveDirection = FVector::ZeroVector;

	//[히트스톱 시작] 플레이어와 대상 보스를 잠시 멈춘다.
	void StartParryHitStop(AMordenBossCharacter* Boss);

	//[히트스톱 종료] 정지를 풀고 예약된 행동을 처리한다.
	void FinishParryHitStop();

	//[히트스톱 입력 보관] 정지 중 입력한 행동 하나를 예약한다.
	bool TryQueueActionDuringHitStop(EMordenActionState RequestedAciton);

	//[패링 판정 타이머] 패링 행동 종료와 별도로 성공 판정 구간을 닫는다.
	FTimerHandle ParryWindowTimerHandle;

	//[검 판정 위치] 블루프린트에서 연결받을 검날 시작점.
	UPROPERTY(Transient)
	USceneComponent* SwordTraceStartComponent = nullptr;

	//[검 판정 위치] 블루프린트에서 연결받을 검날 끝점.
	UPROPERTY(Transient)
	USceneComponent* SwordTraceEndComponent = nullptr;

	//[공격 중복 방지] 이번 공격에서 이미 맞힌 대상을 기록한다.
	UPROPERTY(Transient)
	TSet<TWeakObjectPtr<AActor>> HitActorsThisAttack;

	//[임시 공격 피해] 허수아비 체력 감소 시험에 사용할 피해량.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Combat", meta=(ClampMin="0.0", UIMin="0.0"))
	float AttackDamage = 10.f;

	//[체력 초기화] 게임 시작 시 현재 체력을 최대 체력으로 설정한다.
	virtual void BeginPlay() override;

	//[앉기 높이] 런타임에 교체한 메시의 기립 높이를 기준으로 캡슐 높이 변화를 보정한다.
	virtual void OnEndCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust) override;
	void RestoreMotionMeshHeight(float HeightAdjust);
	TOptional<double> MotionStandingMeshZ;

	//[플레이 종료 정리] 히트스톱 예약과 대상 보스의 정지를 해제한다.
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReaseon) override;

	//[카메라 자동 회전] 매 프레임 입력 경과 시간과 자동 회전을 갱신한다.
	virtual void Tick(float DeltaTime) override;

	//[카메라 자동 회전] 입력 대기 시간과 이동 조건을 확인하고 회전을 갱신한다.
	void UpdateAutoCamera(float DeltaTime);

	//[점프 높이 측정] 지면 위치와 공중 최고점을 기록하고 착지 시 상승 높이를 출력한다.
	void UpdateJumpMeasurement();

	//[개발용 측정] 필요할 때만 점프 높이 측정과 화면 출력을 활성화 한다.
	UPROPERTY(EditDefaultsOnly, Category="Debug")
	bool bEnableJumpMeasurement = false;

	//[카메라 자동 회전] 수동 시선 입력이 멈춘 뒤 기다릴 시간(초).
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Camera|Auto Follow", meta=(ClampMin="0.0", UIMin="0.0"))
	float AutoCameraDelay = 0.35f;

	//[카메라 자동 회전] 이동 방향으로 따라붙는 보간 속도.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Camera|Auto Follow", meta=(ClampMin="0.0", UIMin="0.0"))
	float AutoCameraYawSpeed = 3.f;

	//[카메라 피치 복귀] 이동 중 돌아갈 기본 시선 각도. 음수는 아래쪽이다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Camera|Auto Follow", meta=(ClampMin="-89.0", ClampMax="89.0"))
	float AutoCameraPitch = -8.f;

	//[카메라 피치 복귀] 기본 시선 각도로 따라붙는 보간 속도.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Camera|Auto Follow",meta = (ClampMin = "0.0", UIMin = "0.0"))
	float AutoCameraPitchSpeed = 1.2f;

	//[자동 카메라 제어] 구르기·공격·연출 중 자동 회전을 잠시 막는다.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera|Auto Follow")
	bool bAutoCameraBlocked = false;

	//[카메라 자동 회전] 마지막 수동 시선 입력 이후 경과한 시간(초).
	float TimeSinceLookInput = 0.f;

	//[카메라 페이드] 실행 중 캐릭터의 머티리얼 페이드값을 조절할 인스턴스들.
	UPROPERTY(Transient)
	TArray<UMaterialInstanceDynamic*> CameraFadeMaterials;

	//[카메라 페이드] 실제 카메라 거리가이 값 미만이면 캐릭터를 흐리게 한다(cm).
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Camera|Fade", meta=(ClampMin="1.0", UIMin="1.0"))
	float CameraFadeDistance = 100.f;

	//[카메라 페이드] 가까울 때 캐릭터를 남겨 보일 비율.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Camera|Fade", meta=(ClampMin="0.0", ClampMax="1.0", UIMin="0.0", UIMax="1.0"))
	float CameraFadeMinOpacity = 0.35f;

	//[임시 공격 동작] 몽타주 재생/종료 연결을 시험할 동작. 최종 대검 동작으로 교체한다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Combat|Animation")
	UAnimMontage* AttackMontage = nullptr;

	//[패링 동작] 패링 입력 시 재생할 몽타주를 지정한다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Animation")
	UAnimMontage* ParryMontage = nullptr;

	//[강화 공격 동작] 강화 기회가 있을 때 재생할 전용 몽타주.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Animation")
	UAnimMontage* EmpoweredThrustMontage = nullptr;

	//[공격 전진 거리] 강화 찌르기의 목표 전진 거리(cm).
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Combat|AttackMovement", meta=(ClampMin="0.0", UIMin="0.0"))
	float AttackMovementDistance = 70.f;

	//[공격 전진 시간] 목표 전진 거리를 이동하는 시간(초).
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Combat|AttackMovement", meta=(ClampMin="0.01", UIMin="0.01"))
	float AttackMovementDuration = 0.2f;

	//[현재 공격 동작] 일반·강화 중 이번 공격에 선택한 몽타주를 기록한다.
	UPROPERTY(Transient)
	UAnimMontage* ActiveAttackMontage = nullptr;

	//[임시 피격 동작] 피격 시 재생할 몽타주. 최종 대검 피격 동작으로 교체한다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Combat|Animation")
	UAnimMontage* HitReactMontage = nullptr;

	//[피격 후퇴 거리] 살아 있는 상태로 맞았을 때 밀려나는 목표 거리(cm).
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Combat|HitReact", meta=(ClampMin="0.0", UIMin="0.0"))
	float HitReactKnockbackDistance = 70.f;

	//[피격 후퇴 시간] 목표 후퇴 거리를 이동하는 시간(초).
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Combat|HitReact", meta=(ClampMin="0.01", UIMin="0.01"))
	float HitReactKnockbackDuration = 0.3f;

	//[임시 사망 동작] 사망 시 재생하고 마지막 자세를 유지할 몽타주.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Combat|Animation")
	UAnimMontage* DeathMontage = nullptr;

	//[카메라 페이드] 현재 카메라 거리를 기준으로 머티리얼 값을 갱신한다.
	void UpdateCameraFade();

	//[검 충돌 검사] 공격 판정 구간에 검 시작점과 끝점 사이를 검사한다.
	void UpdateSwordTrace();

	//[구르기 갱신] 이동 시간이 끝나면 멈추고 남은 회복 시간을 유지한다.
	void UpdateRollMovement(float DeltaTime);

	//[이동 기준] 방향 입력이 이어지고 있는지 기록한다.
	bool bHasMoveInput = false;

	//[이동 기준] 입력을 시작할 때의 기준 좌우 각도. 자동 카메라 회전으로 이동방향이 튀지 않게 한다.
	float MoveReferenceYaw = 0.f;

	//[이동 기준] 마지막으로 받은 좌우.앞뒤 입력값.
	FVector2D LastMoveInput = FVector2D::ZeroVector;

	//[구르기 방향] 구르기 시작 순간의 월드 방향을 저장하고 종료까지 유지한다.
	FVector RollDirection = FVector::ZeroVector;

	//[임시 구르기 시간] 실제 구르기 애니메이션 연결 전 사용할 시간(초).
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Combat|Roll", meta=(ClampMin="0.01", UIMin="0.01"))
	float RollDuration = 0.55f;

	//[구르기 이동 거리] 장애물이 없을 때 이동할 목표 거리(cm).
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Combat|Roll", meta=(ClampMin="0.0", UIMin="0.0"))
	float RollDistance = 225.f;

	//[구르기 이동 시간] 전체 동작 중 실제로 이동하는 시간(초).
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Combat|Roll", meta=(ClampMin="0.01", UIMin="0.01"))
	float RollMoveDuration = 0.4f;

	//[구르기 경과 시간] 이동 구간과 회복 구간을 나누는 데 사용한다.
	float RollElapsedTime = 0.f;

	//[구르기 재사용 대기] 구르기가 끝난 뒤 기다려야 하는 시간(초).
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Combat|Roll", meta=(ClampMin="0.0", UIMin="0.0"))
	float RollCooldown = 5.f;

	//[구르기 재사용 가능 시각] 이 시각부터 다음 구르기를 허용한다.
	float NextRollAvailableTime = 0.f;

	//[이동 속도 복원] 구르기 직전의 일반 이동 속도를 보관한다.
	float SavedWalkSpeedBeforeRoll = 0.f;

	//[점프 높이 측정] 점프 전 지면에 있을 때의 캐릭터 Z 위치.
	float JumpStartZ = 0.f;

	//[점프 높이 측정] 점프 중 가장 높았던 Z 위치.
	float JumpPeakZ = 0.f;

	//[점프 높이 측정] 현재 점프 높이를 기록 중인지 여부.
	bool bMeasuringJump = false;

public:

	/** Returns CameraBoom subobject **/
	FORCEINLINE class USpringArmComponent* GetCameraBoom() const { return CameraBoom; }

	/** Returns FollowCamera subobject **/
	FORCEINLINE class UCameraComponent* GetFollowCamera() const { return FollowCamera; }
};

