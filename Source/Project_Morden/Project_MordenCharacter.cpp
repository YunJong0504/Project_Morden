// Copyright Epic Games, Inc. All Rights Reserved.

#include "Project_MordenCharacter.h"
#include "MordenCombatEffects.h"
#include "MordenAudio.h"
#include "MordenMotion.h"
#include "Engine/LocalPlayer.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/Controller.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputActionValue.h"
#include "Project_Morden.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/DamageType.h"
#include "MordenBossCharacter.h"
#include "MordenTutorialVine.h"
#include "Project_MordenGameMode.h"
#include "GameFramework/RootMotionSource.h"

AProject_MordenCharacter::AProject_MordenCharacter()
{
	// Set size for collision capsule
	GetCapsuleComponent()->InitCapsuleSize(42.f, 96.0f);
		
	// Don't rotate when the controller rotates. Let that just affect the camera.
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	// Configure character movement
	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->RotationRate = FRotator(0.0f, 500.0f, 0.0f);

	// Note: For faster iteration times these variables, and many more, can be tweaked in the Character Blueprint
	// instead of recompiling to adjust them
	GetCharacterMovement()->JumpZVelocity = 500.f;
	GetCharacterMovement()->AirControl = 0.35f;
	GetCharacterMovement()->MaxWalkSpeed = 500.f;
	GetCharacterMovement()->MinAnalogWalkSpeed = 20.f;
	GetCharacterMovement()->BrakingDecelerationWalking = 2000.f;
	GetCharacterMovement()->BrakingDecelerationFalling = 1500.0f;

	//[앉기 허용] 이동 컴포넌트가 앉기 상태를 사용할 수 있도록 설정한다.
	GetCharacterMovement()->GetNavAgentPropertiesRef().bCanCrouch = true;

	//[카메라 자동 회전] 매 프레임 Tick 함수를 실행하도록 허용한다.
	PrimaryActorTick.bCanEverTick = true;

	// Create a camera boom (pulls in towards the player if there is a collision)
	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = 400.0f;
	CameraBoom->bUsePawnControlRotation = true;

	// Create a follow camera
	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;

	// Note: The skeletal mesh and anim blueprint references on the Mesh component (inherited from Character) 
	// are set in the derived blueprint asset named ThirdPersonCharacter (to avoid direct content references in C++)
}

void AProject_MordenCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	// Set up action bindings
	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent)) 
	{
		//[점프 입력] 캐릭터의 점프 함수를 거쳐 상태에 따른 제한을 적용한다.
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Started, this, &AProject_MordenCharacter::DoJumpStart);
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Completed, this, &AProject_MordenCharacter::DoJumpEnd);

		//[앉기 입력] 누르면 앉고, 놓거나 입력이 취소되면 앉기를 해제한다.
		EnhancedInputComponent->BindAction(CrouchAction, ETriggerEvent::Started, this, &AProject_MordenCharacter::StartCrouch);
		EnhancedInputComponent->BindAction(CrouchAction, ETriggerEvent::Completed, this, &AProject_MordenCharacter::StopCrouch);
		EnhancedInputComponent->BindAction(CrouchAction, ETriggerEvent::Canceled, this, &AProject_MordenCharacter::StopCrouch);

		//[구르기 입력] 왼쪽 Shift 입력이 시작될 때 한 번 호출한다.
		EnhancedInputComponent->BindAction(RollAction, ETriggerEvent::Started, this, &AProject_MordenCharacter::StartRoll);

		//[공격 입력] 왼쪽 마우스 버튼을 누르기 시작할 때 호출한다.
		EnhancedInputComponent->BindAction(AttackAction, ETriggerEvent::Started, this, &AProject_MordenCharacter::StartAttack);

		//[패링 입력] 오른쪽 마우스 버튼을 누르기 시작할 때 호출한다.
		EnhancedInputComponent->BindAction(ParryAction, ETriggerEvent::Started, this, &AProject_MordenCharacter::StartParry);

		// Moving
		EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AProject_MordenCharacter::Move);

		//[이동 입력 종료] 정상 종료와 취소 모두 이동 기준을 정리한다.
		EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Completed, this, &AProject_MordenCharacter::StopMove);
		EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Canceled, this, &AProject_MordenCharacter::StopMove);

		EnhancedInputComponent->BindAction(MouseLookAction, ETriggerEvent::Triggered, this, &AProject_MordenCharacter::Look);

		// Looking
		EnhancedInputComponent->BindAction(LookAction, ETriggerEvent::Triggered, this, &AProject_MordenCharacter::Look);
	}
	else
	{
		UE_LOG(LogProject_Morden, Error, TEXT("'%s' Failed to find an Enhanced Input component! This template is built to use the Enhanced Input system. If you intend to use the legacy system, then you will need to update this C++ file."), *GetNameSafe(this));
	}
}

void AProject_MordenCharacter::Move(const FInputActionValue& Value)
{
	// input is a Vector2D
	FVector2D MovementVector = Value.Get<FVector2D>();

	// route the input
	DoMove(MovementVector.X, MovementVector.Y);
}

void AProject_MordenCharacter::Look(const FInputActionValue& Value)
{
	// input is a Vector2D
	FVector2D LookAxisVector = Value.Get<FVector2D>();

	// route the input
	DoLook(LookAxisVector.X, LookAxisVector.Y);
}

void AProject_MordenCharacter::DoMove(float Right, float Forward)
{
	//[히트스톱 방향 기록] 이동하지 않고 구르기에 사용할 방향만 저장한다.
	if (bIsParryHitStopActive)
	{
		StopMove();

		const FRotator ReferenceRotation =
			GetController() ? GetController()->GetControlRotation() : GetActorRotation();
		const FRotator YawRotation(0.f, ReferenceRotation.Yaw, 0.f);

		HitStopMoveDirection = (
			FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X) * Forward
			+ FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y) * Right
			).GetSafeNormal2D();

		ConsumeMovementInputVector();
		return;
	}

	//[이동 제한] 다른 행동 중이거나 일어서기 준비 중이면 이동을 막는다.
	if (CurrentActionState != EMordenActionState::Idle || bIsStandingForAction || bIsParryHitStopActive)
	{
		StopMove();
		return;
	}

	//[이동 입력 종료] 방향 입력이 없으면 다음 입력에서 기주을 새로 잡는다.
	const FVector2D MoveInput(Right, Forward);

	if (MoveInput.IsNearlyZero())
	{
		bHasMoveInput = false;
		LastMoveInput = FVector2D::ZeroVector;
		return;
	}

	if (GetController() != nullptr)
	{
		//[이동 기준 저장] 이동을 시작하거나 방향키 조합이 바뀌면 현재 시선을 기준으로 잡는다.
		if (!bHasMoveInput || !MoveInput.Equals(LastMoveInput))
		{
			MoveReferenceYaw = GetController()->GetControlRotation().Yaw;
		}

		//[이동 입력 저장] 같은 입력이 유지되는 동안 기준 방향을 보존한다.
		bHasMoveInput = true;
		LastMoveInput = MoveInput;

		//[이동 방향 고정] 자동 카메라 회전과 분리된 기준으로 이동 방향을 계산한다.
		const FRotator YawRotation(0.f, MoveReferenceYaw, 0.f);

		// get forward vector
		const FVector ForwardDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);

		// get right vector 
		const FVector RightDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);

		// add movement 
		AddMovementInput(ForwardDirection, Forward);
		AddMovementInput(RightDirection, Right);
	}
}

void AProject_MordenCharacter::DoLook(float Yaw, float Pitch)
{
	//[수동 시선 우선] 실제 시선 입력이 있으면 자동 회전 대기 시간을 초기화한다.
	if (!FMath::IsNearlyZero(Yaw) || !FMath::IsNearlyZero(Pitch))
	{
		TimeSinceLookInput = 0.f;
	}

	if (GetController() != nullptr)
	{
		// add yaw and pitch input to controller
		AddControllerYawInput(Yaw);
		AddControllerPitchInput(Pitch);

		//[수동 시선 우선] 이동 중 직접 좌우 시선을 조작하면 다음 이동 처리에서 기준을 다시 잡는다.
		if (bHasMoveInput && !FMath::IsNearlyZero(Yaw))
		{
			bHasMoveInput = false;
		}
	}
}

void AProject_MordenCharacter::OnEndCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust)
{
	Super::OnEndCrouch(HalfHeightAdjust, ScaledHalfHeightAdjust);
	RestoreMotionMeshHeight(0.f);
}

void AProject_MordenCharacter::RestoreMotionMeshHeight(float HeightAdjust)
{
	//[높이 복원] 엔진이 설정한 클래스 기본 높이를 교체된 메시의 기준 높이로 보정한다.
	USkeletalMeshComponent* Body = GetMesh();
	if (!MotionStandingMeshZ.IsSet() || !Body)
	{
		return;
	}

	FVector Location = Body->GetRelativeLocation();
	Location.Z = MotionStandingMeshZ.GetValue() + HeightAdjust;
	Body->SetRelativeLocation(Location);
	CacheInitialMeshOffset(Location, Body->GetRelativeRotation());
}

void AProject_MordenCharacter::DoJumpStart()
{
	//[점프 제한] 피격·사망 또는 일어서기 준비 중이면 점프를 막는다.
	if (CurrentActionState == EMordenActionState::HitReact || CurrentActionState == EMordenActionState::Dead || bIsStandingForAction
		|| bIsParryHitStopActive)
	{
		return;
	}
	
	// signal the character to jump
	Jump();
}

void AProject_MordenCharacter::DoJumpEnd()
{
	// signal the character to stop jumping
	StopJumping();
}

void AProject_MordenCharacter::BeginPlay()
{
	//[체력 검증] 최대 체력이 최소 1 이상이 되도록 보정한다.
	MaxHealth = FMath::Max(MaxHealth, 1.f);

	//[체력 초기화] 검증된 최대 체력으로 현재 체력을 채운다.
	CurrentHealth = MaxHealth;

	//[12월 전달본] 전투 상태와 입력 처리는 그대로 두고 재생할 동작만 교체한다.
	if (auto* Motion = UMordenMotion::Apply(this, false))
	{
		//[기립 기준] 에셋 적용 직후의 상대 높이를 보관한다.
		MotionStandingMeshZ = GetMesh()->GetRelativeLocation().Z;
		RestoreMotionMeshHeight(0.f);
		AttackMontage = Motion->Clip(TEXT("Attack"));
		EmpoweredThrustMontage = Motion->Clip(TEXT("Thrust"));
		ParryMontage = Motion->Clip(TEXT("Parry"));
		HitReactMontage = Motion->Clip(TEXT("Hit"));
		DeathMontage = Motion->Clip(TEXT("Death"));
		RollDuration = 0.67f;
		CameraBoom->TargetArmLength = 380.f;
		CameraBoom->SocketOffset.Y = 50.f;
	}

	//[카메라 페이드 초기화] 캐릭터의 각 머티리얼 슬롯에 전용 동적 인스턴스를 만든다.
	CameraFadeMaterials.Reset();

	if (USkeletalMeshComponent* CharacterMesh = GetMesh())
	{
		for (int32 SlotIndex = 0; SlotIndex < CharacterMesh->GetNumMaterials(); ++SlotIndex)
		{
			UMaterialInstanceDynamic* DynamicMaterial = CharacterMesh->CreateDynamicMaterialInstance(SlotIndex);

			if (DynamicMaterial)
			{
				//[카메라 페이드 초기화] 시작 시 캐릭터가 완전히 보이도록 설정한다.
				DynamicMaterial->SetScalarParameterValue(TEXT("CameraFadeOpacity"), 1.f);

				CameraFadeMaterials.Add(DynamicMaterial);
			}
		}
	}

	//[시작 처리] 체력 초기화 후 부모의 시작 처리를 실행한다.
	Super::BeginPlay();
}

void AProject_MordenCharacter::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	MordenCombatEffects::Stop(ThrustReadyEffect);
	MordenCombatEffects::Stop(ThrustStreakEffect);
	//[예약 취소] 플레이 종료 중에는 저장한 행동을 실행하지 않는다.
	PendingActionAfterHitStop = EMordenActionState::Idle;
	GetWorldTimerManager().ClearTimer(ParryHitStopTimerHandle);

	//[정지 해제] 함께 멈춘 보스와 플레이어의 상태를 복원한다.
	FinishParryHitStop();

	Super::EndPlay(EndPlayReason);
}

void AProject_MordenCharacter::StartCrouch()
{
	//[앉기 입력 기록] 행동 중에도 C키 유지 여부는 저장한다.
	bIsCrouchInputHeld = true;

	//[앉기 조건] 다른 행동 중이거나 일어서기 준비 중이면 앉기를 보류한다.
	if (!CanStartAction())
	{
		return;
	}

	//[앉기 시작] 기본 상태일 때 앉기를 요청한다.
	Crouch();
}

void AProject_MordenCharacter::OnStartCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust)
{
	Super::OnStartCrouch(HalfHeightAdjust, ScaledHalfHeightAdjust);
	RestoreMotionMeshHeight(HalfHeightAdjust);

	//[앉기 기록] 입력 요청이 아닌 실제 캡슐 전환 성공 시점에 기록한다.
	if (!IsPlayerControlled()) { return; }
	auto* Mode = GetWorld()->GetAuthGameMode<AProject_MordenGameMode>();
	if (!Mode || Mode->GetCurrentPhase() != EMordenGamePhase::Tutorial) { return; }
	Mode->RecordTutorialCrouch();

	//[출구 안에서 앉기] 먼저 진입한 경우 다시 밖으로 나갔다 들어올 필요가 없다.
	TArray<AActor*> Overlaps;
	GetOverlappingActors(Overlaps, AMordenTutorialCheckpoint::StaticClass());
	for (auto* Actor : Overlaps)
	{
		if (CastChecked<AMordenTutorialCheckpoint>(Actor)->Lesson == EMordenLesson::Crouch)
		{
			Mode->CompleteLesson(EMordenLesson::Crouch);
			break;
		}
	}
}

void AProject_MordenCharacter::StopCrouch()
{
	//[앉기 입력 해제] C키를 놓은 상태를 저장한다.
	bIsCrouchInputHeld = false;

	//[앉기 종료] 키를 놓으면 일어서기를 요청한다.
	UnCrouch();
}

bool AProject_MordenCharacter::TryStandBeforeAction(EMordenActionState RequestedAction)
{
	//[중복 예약 방지] 이미 일어서는 중이면 추가 요청을 막는다.
	if (bIsStandingForAction)
	{
		return true;
	}

	//[서 있는 상태] 앉기 요청도 없으면 기존 행동을 바로 진행한다.
	if (!bIsCrouched && !GetCharacterMovement()->bWantsToCrouch)
	{
		return false;
	}

	//[행동 예약] 일어서기 준비 중에는 다른 행동을 시작하지 않는다.
	PendingActionAfterStand = RequestedAction;
	bIsStandingForAction = true;

	//[구르기 방향 예약] 이동 입력을 비우기 전에 시작 방향을 저장한다.
	PendingRollDirection = FVector::ZeroVector;

	if (RequestedAction == EMordenActionState::Rolling)
	{
		PendingRollDirection = GetLastMovementInputVector().GetSafeNormal2D();

		if (PendingRollDirection.IsNearlyZero())
		{
			PendingRollDirection = GetActorForwardVector().GetSafeNormal2D();
		}
	}

	//[이동 정리] 일어서는 동안 수평 이동을 멈춘다.
	StopMove();
	ConsumeMovementInputVector();
	GetCharacterMovement()->Velocity.X = 0.f;
	GetCharacterMovement()->Velocity.Y = 0.f;

	//[기립 요청] 실제로 일어설 수 있는지는 완료 시 다시 확인한다.
	UnCrouch();

	GetWorldTimerManager().SetTimer(StandForActionTimerHandle, this, &AProject_MordenCharacter::FinishStandBeforeAction, 0.3f, false);

	return true;
}

void AProject_MordenCharacter::FinishStandBeforeAction()
{
	//[예약 확인] 취소된 기립 요청은 실행하지 않는다.
	if (!bIsStandingForAction)
	{
		return;
	}

	const EMordenActionState RequestedAction = PendingActionAfterStand;

	PendingActionAfterStand = EMordenActionState::Idle;
	bIsStandingForAction = false;

	//[행동 가능 확인] 준비 중 피격되거나 사망했다면 실행하지 않는다.
	if (!CanStartAction())
	{
		PendingRollDirection = FVector::ZeroVector;
		return;
	}

	//[천장 확인] 일어서지 못했다면 예약한 행동을 취소한다.
	if (bIsCrouched)
	{
		PendingRollDirection = FVector::ZeroVector;
		if (bIsCrouchInputHeld)
		{
			Crouch();
		}
		return;
	}

	//[예약 행동 실행] 실제 행동의 시작 조건도 다시 검사한다.
	switch (RequestedAction)
	{
	case EMordenActionState::Attacking:
		StartAttack();
		break;

	case EMordenActionState::Parrying:
		StartParry();
		break;

	case EMordenActionState::Rolling:
		StartRoll();
		break;

	default:
		break;
	}

	//[예약 방향 정리] 행동 시작 여부와 관계없이 남은 예약 방향을 지운다.
	PendingRollDirection = FVector::ZeroVector;

	//[시작 실패 복귀] 행동이 시작되지 않았고 C키가 눌려 있으면 다시 앉는다.
	if (CurrentActionState == EMordenActionState::Idle && bIsCrouchInputHeld)
	{
		Crouch();
	}
}

void AProject_MordenCharacter::UpdateThrustReadyEffect()
{
	const bool bReady = bHasEmpoweredThrustOpportunity && EmpoweredThrustTarget.IsValid()
		&& CurrentHealth > 0.f && !IsHidden() && Cast<UMordenMotion>(GetMesh()->GetAnimInstance());
	if (!bReady)
	{
		MordenCombatEffects::Stop(ThrustReadyEffect);
		bThrustReadyEffectRequested = false;
		return;
	}
	if (!bThrustReadyEffectRequested)
	{
		bThrustReadyEffectRequested = true;
		if (IsValid(SwordTraceStartComponent))
		{
			ThrustReadyEffect = MordenCombatEffects::Attached(TEXT("Combat/Player/NS_Player_ThrustReady_v04"),
				SwordTraceStartComponent->GetAttachParent());
		}
	}
}

void AProject_MordenCharacter::SpawnGroundDust(bool bRoll, const FVector& GroundPoint)
{
	if (!Cast<UMordenMotion>(GetMesh()->GetAnimInstance()) || IsHidden()) { return; }
	if (auto* Dust = MordenCombatEffects::At(this, bRoll ? TEXT("Combat/Player/NS_Player_RollDust_v06")
		: TEXT("Combat/Player/NS_Player_LandDust_v04"), GroundPoint, false))
	{
		Dust->SetVariableLinearColor(TEXT("User.DustColor"), FLinearColor(0.040f, 0.038f, 0.043f, 0.85f));
		Dust->Activate(true);
	}
}

void AProject_MordenCharacter::Landed(const FHitResult& Hit)
{
	Super::Landed(Hit);
	if (CurrentHealth > 0.f) { SpawnGroundDust(false, Hit.ImpactPoint); }
}

void AProject_MordenCharacter::StartRoll()
{
	//[히트스톱 구르기 예약] 정지 중에는 입력만 저장하고 실행은 미룬다.
	if (TryQueueActionDuringHitStop(EMordenActionState::Rolling))
	{
		return;
	}

	//[구르기 시작 조건] 다른 행동 중이거나 재사용 대기 중이면 막는다.
	if (!CanStartAction() || GetWorld()->GetTimeSeconds() < NextRollAvailableTime)
	{
		return;
	}

	//[앉은 상태 구르기 준비] 먼저 일어선 뒤 구르기를 다시 요청한다.
	if (TryStandBeforeAction(EMordenActionState::Rolling))
	{
		return;
	}

	//[구르기 방향 선택] 기립 전에 저장한 방향이 있으면 먼저 사용한다.
	RollDirection = PendingRollDirection.IsNearlyZero()	? GetLastMovementInputVector().GetSafeNormal2D() : PendingRollDirection;

	//[예약 방향 소모] 사용한 방향이 다음 구르기에 남지 않도록 지운다.
	PendingRollDirection = FVector::ZeroVector;

	//[제자리 구르기 방향] 이동 입력이 없으면 캐릭터가 바라보는 방향을 사용한다.
	if (RollDirection.IsNearlyZero())
	{
		RollDirection = GetActorForwardVector().GetSafeNormal2D();
	}

	//[구르기 시작 방향] 저장한 구르기 방향을 바라본다.
	SetActorRotation(RollDirection.Rotation());

	//[구르기 시작] 행동 상태를 구르기로 변경한다.
	SetActionState(EMordenActionState::Rolling);
	SpawnGroundDust(true, GetActorLocation() - FVector::UpVector * GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
	if (auto* Motion = Cast<UMordenMotion>(GetMesh()->GetAnimInstance()))
	{
		Motion->FastCloth(true);
		Motion->Play(TEXT("Roll"));
	}

	//[이동 속도 보관] 구르기가 끝나면 복원할 이동 속도를 저장한다.
	SavedWalkSpeedBeforeRoll = GetCharacterMovement()->MaxWalkSpeed;

	//[구르기 입력 정리] 시작 방향을 저장한 뒤 기존 이동 입력을 비운다.
	StopMove();
	ConsumeMovementInputVector();

	//[구르기 방향 고정] 이전 수평 속도를 없애 저장한 방향으로만 출발한다.
	GetCharacterMovement()->Velocity.X = 0.f;
	GetCharacterMovement()->Velocity.Y = 0.f;

	//[구르기 시간 초기화] 새 구르기의 이동·회복 시간을 처음부터 계산한다.
	RollElapsedTime = 0.f;

	//[구르기 이동 준비] 전체 시간보다 길지 않도록 이동 시간을 보정한다.
	const float MoveDuration = FMath::Clamp(
		RollMoveDuration, 0.01f, FMath::Max(RollDuration, 0.01f)
	);

	//[구르기 이동 등록] 저장한 방향으로 목표 거리를 이동한다.
	TSharedPtr<FRootMotionSource_ConstantForce> RollMovement = MakeShared<FRootMotionSource_ConstantForce>();

	RollMovement->InstanceName = FName(TEXT("MordenRoll"));
	RollMovement->AccumulateMode = ERootMotionAccumulateMode::Override;
	RollMovement->Priority = 500;
	RollMovement->Duration = MoveDuration;

	//[이동 종료 시간 보정] 마지막 프레임에도 남은 이동 시간만 적용한다.
	RollMovement->Settings.UnSetFlag(ERootMotionSourceSettingsFlags::DisablePartialEndTick);

	RollMovement->Force = RollDirection * FMath::Max(RollDistance, 0.f) / MoveDuration;

	//[구르기 종료 속도] 이동 효과가 끝나면 남은 수평 속도를 제거한다.
	RollMovement->FinishVelocityParams.Mode = ERootMotionFinishVelocityMode::ClampVelocity;
	RollMovement->FinishVelocityParams.ClampVelocity = 0.f;

	GetCharacterMovement()->ApplyRootMotionSource(RollMovement);

	//[튜토리얼 구르기] 행동 제한과 재사용 대기 검사를 통과한 실제 구르기만 기록한다.
	if (IsPlayerControlled())
	{
		if (auto* Mode = GetWorld()->GetAuthGameMode<AProject_MordenGameMode>())
		{
			Mode->RecordTutorialRoll();
		}
	}

	//[구르기 종료] 설정한 시간이 지나면 구르기 상태를 끝낸다.
	ScheduleActionEnd(EMordenActionState::Rolling, FMath::Max(RollDuration, 0.01f));
}

void AProject_MordenCharacter::StartAttackMovement()
{
	//[전진 조건] 살아 있는 공격 상태에서만 전진한다.
	if (CurrentHealth <= 0.f || CurrentActionState != EMordenActionState::Attacking)
	{
		return;
	}

	//[기존 이동 정리] 이전 공격의 전진 효과를 제거한다.
	StopAttackMovement();

	//[찌르기 거리] 가까우면 제자리에서 공격하고, 부족한 거리만 최대 전진 거리까지 이동한다.
	const auto* Boss = CurrentEmpoweredAttackTarget.Get();
	if (!bIsCurrentAttackEmpowered || !IsValid(Boss)) { return; }

	const FVector ToBoss = Boss->GetActorLocation() - GetActorLocation();
	const FVector Direction = ToBoss.GetSafeNormal2D();
	if (Direction.IsNearlyZero()) { return; }

	//[검 정렬] 기존 정면 206cm, 측면 22cm의 배치에서 사용하던 검 각도를 회전으로만 보정한다.
	constexpr float StandOff = 206.f;
	if (Cast<UMordenMotion>(GetMesh()->GetAnimInstance()))
	{
		const float BladeOffset = 21.f - FMath::RadiansToDegrees(FMath::Atan2(22.f, StandOff));
		SetActorRotation(FRotator(0.f, Direction.Rotation().Yaw - BladeOffset, 0.f));
	}

	const float Distance = FMath::Clamp(static_cast<float>(ToBoss.Size2D()) - StandOff, 0.f, FMath::Max(AttackMovementDistance, 0.f));
	if (Distance <= KINDA_SMALL_NUMBER) { return; }
	const FVector Displacement = Direction * Distance;
	const float MoveDuration = FMath::Max(AttackMovementDuration, 0.01f);

	//[전진 이동 설정] 공통 거리와 시간으로 이동 속도를 계산한다.
	TSharedPtr<FRootMotionSource_ConstantForce> AttackMovement =
		MakeShared<FRootMotionSource_ConstantForce>();

	AttackMovement->InstanceName = FName(TEXT("MordenAttackMovement"));
	AttackMovement->AccumulateMode = ERootMotionAccumulateMode::Override;
	AttackMovement->Priority = 500;
	AttackMovement->Duration = MoveDuration;
	AttackMovement->Force =
		Displacement / MoveDuration;

	//[이동 시간 보정] 마지막 프레임을 보정하고 수직 이동은 유지한다.
	AttackMovement->Settings.UnSetFlag(ERootMotionSourceSettingsFlags::DisablePartialEndTick);
	AttackMovement->Settings.SetFlag(ERootMotionSourceSettingsFlags::IgnoreZAccumulate);

	//[종료 속도] 전진이 끝난 뒤 미끄러지지 않도록 한다.
	AttackMovement->FinishVelocityParams.Mode = ERootMotionFinishVelocityMode::ClampVelocity;
	AttackMovement->FinishVelocityParams.ClampVelocity = 0.f;

	GetCharacterMovement()->ApplyRootMotionSource(AttackMovement);
}

void AProject_MordenCharacter::StopAttackMovement()
{
	//[공격 전진 해제] 남아 있는 전진 이동 효과를 제거한다.
	GetCharacterMovement()->RemoveRootMotionSource(FName(TEXT("MordenAttackMovement")));

	//[잔여 속도 정리] 수직 속도는 유지하고 수평 속도만 없앤다.
	GetCharacterMovement()->Velocity.X = 0.f;
	GetCharacterMovement()->Velocity.Y = 0.f;
}

void AProject_MordenCharacter::StartAttack()
{
	//[히트스톱 공격 예약] 정지 중에는 입력만 저장하고 실행은 미룬다.
	if (TryQueueActionDuringHitStop(EMordenActionState::Attacking))
	{
		return;
	}

	// [공격 시작 조건] 다른 행동 중이거나 몽타주가 없으면 시작하지 않는다.
	if (!CanStartAction() || GetCharacterMovement()->IsFalling())
	{
		return;
	}

	// [애니메이션 확인] 캐릭터의 애니메이션 인스턴스를 가져온다.
	UAnimInstance* AnimInstance = GetMesh() ? GetMesh()->GetAnimInstance() : nullptr;

	if (!AnimInstance)
	{
		return;
	}

	//[공격 종류 선택] 재생 전에 유효한 강화 기회인지 확인한다.
	AMordenBossCharacter* OpportunityBossForSelection = EmpoweredThrustTarget.Get();

	const bool bUseEmpoweredMontage = bHasEmpoweredThrustOpportunity && IsValid(OpportunityBossForSelection)
		&& OpportunityBossForSelection->IsParryReactionActive();

	UAnimMontage* SelectedMontage = bUseEmpoweredMontage ? EmpoweredThrustMontage : AttackMontage;

	//[공격 동작 누락] 선택한 몽타주가 없으면 기회를 소모하지 않고 시작을 보류한다.
	if (!SelectedMontage)
	{
		return;
	}

	//[앉은 상태 공격 준비] 먼저 일어선 뒤 공격을 다시 요청한다.
	if (TryStandBeforeAction(EMordenActionState::Attacking))
	{
		return;
	}

	auto* NewMotion = Cast<UMordenMotion>(AnimInstance);
	if (bUseEmpoweredMontage && NewMotion && NewMotion->Montage_IsPlaying(NewMotion->Clip(TEXT("Recoil")))
		&& NewMotion->Montage_GetPosition(NewMotion->Clip(TEXT("Recoil"))) < 0.43f)
	{
		bQueuedRiposte = true;
		return;
	}
	bQueuedRiposte = false;
	ActiveAttackMontage = SelectedMontage;
	if (auto* Motion = Cast<UMordenMotion>(AnimInstance)) { Motion->ResetWindow(); }

	// [공격 시작] 이전 임시 예약을 정리하고 공격 상태로 들어간다.
	GetWorldTimerManager().ClearTimer(ActionEndTimerHandle);

	//[공격 기록 초기화] 새 공격을 시작할 때 이전에 맞힌 대상 기록을 비운다.
	HitActorsThisAttack.Reset();

	SetActionState(EMordenActionState::Attacking);

	// [공격 재생] 재생에 실패하면 공격 상태를 바로 종료한다.
	if (AnimInstance->Montage_Play(ActiveAttackMontage, 1.f, EMontagePlayReturnType::MontageLength,
		NewMotion && bUseEmpoweredMontage ? 0.1f : 0.f) <= 0.f)
	{
		ActiveAttackMontage = nullptr;
		FinishAction(EMordenActionState::Attacking);
		return;
	}

	//[이번 공격 강화 판정] 시작 시점에 유효한 보스 반응 기회인지 확인한다.
	AMordenBossCharacter* OpportunityBoss = OpportunityBossForSelection;

	bIsCurrentAttackEmpowered = bUseEmpoweredMontage;

	CurrentEmpoweredAttackTarget.Reset();

	if (bIsCurrentAttackEmpowered)
	{
		CurrentEmpoweredAttackTarget = OpportunityBoss;
	}

	//[공격 시작 소모] 타격 여부와 관계없이 사용 가능한 기회를 지운다.
	bHasEmpoweredThrustOpportunity = false;
	EmpoweredThrustTarget.Reset();

	// [종료 신호 연결] 정상 종료·중단 시 공격 종료 함수를 호출한다.
	FOnMontageEnded EndDelegate;
	EndDelegate.BindUObject(this, &AProject_MordenCharacter::OnAttackMontageEnded);

	AnimInstance->Montage_SetEndDelegate(EndDelegate, ActiveAttackMontage);

	//[공격 전진 시작] 일반 평타는 제자리에서 공격하고 강화 찌르기만 전진한다.
	if (bIsCurrentAttackEmpowered)
	{
		StartAttackMovement();
		MordenCombatEffects::Stop(ThrustReadyEffect);
		bThrustReadyEffectRequested = false;
		if (NewMotion && IsValid(SwordTraceStartComponent))
		{
			ThrustStreakEffect = MordenCombatEffects::Attached(TEXT("Combat/Player/NS_Player_ThrustStreak_v03"),
				SwordTraceStartComponent->GetAttachParent());
		}
	}
}

void AProject_MordenCharacter::StartParry()
{
	//[히트스톱 패링 예약] 정지 중에는 입력만 저장하고 실행은 미룬다.
	if (TryQueueActionDuringHitStop(EMordenActionState::Parrying))
	{
		return;
	}

	//[행동 중복 방지] 다른 행동 중이면 이번 입력을 처리하지 않는다.
	if (!CanStartAction())
	{
		return;
	}

	//[앉은 상태 패링 준비] 먼저 일어선 뒤 패링을 다시 요청한다.
	if (TryStandBeforeAction(EMordenActionState::Parrying))
	{
		return;
	}

	//[패링 시작] 행동 상태를 패링으로 변경한다.
	SetActionState(EMordenActionState::Parrying);

	//[패링 동작 재생] 지정된 몽타주로 패링 동작을 시작한다.
	UAnimInstance* AnimInstance = GetMesh() ? GetMesh()->GetAnimInstance() : nullptr;
	if (AnimInstance && ParryMontage)
	{
		AnimInstance->Montage_Play(ParryMontage);
	}

	//[패링 판정 시작] 입력 직후 성공 판정 구간을 연다.
	SetParryWindowActive(true);

	//[패링 판정 예약] 지정한 시간이 지나면 성공 판정 구간만 닫는다.
	GetWorldTimerManager().SetTimer(ParryWindowTimerHandle, this, &AProject_MordenCharacter::CloseParryWindow, FMath::Max(ParryWindowDuration, 0.01f), false);

	//[행동 종료] 1초 뒤 패링 상태를 종료한다.
	ScheduleActionEnd(EMordenActionState::Parrying, 1.f);
}

void AProject_MordenCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	UpdateThrustReadyEffect();

	//[구르기 갱신] 이동 구간과 회복 구간을 나누어 처리한다.
	UpdateRollMovement(DeltaTime);

	//[카메라 자동 회전] 프레임 수 대신 경과 시간을 누적한다.
	TimeSinceLookInput += DeltaTime;

	//[카메라 자동 회전] 대기 시간과 이동 조건에 따라 회전을 갱신한다.
	UpdateAutoCamera(DeltaTime);

	//[카메라 페이드] 카메라가 가까워지면 캐릭터의 화면 가림을 줄인다.
	UpdateCameraFade();

	//[검 충돌 검사] 매 프레임 공격 판정 구간인지 확인하고 검을 검사한다.
	if (auto* Motion = Cast<UMordenMotion>(GetMesh()->GetAnimInstance()))
	{
		if (CurrentActionState == EMordenActionState::Idle && !bIsParryHitStopActive)
		{
			if (bQueuedRiposte && (!bHasEmpoweredThrustOpportunity || !Motion->Montage_IsPlaying(Motion->Clip(TEXT("Recoil")))))
			{
				bQueuedRiposte = false;
			}
			if (bQueuedRiposte && Motion->Montage_GetPosition(Motion->Clip(TEXT("Recoil"))) >= 0.43f)
			{
				bQueuedRiposte = false;
				StartAttack();
			}
			if (CurrentActionState == EMordenActionState::Idle) { Motion->UpdateMovement(this); }
		}
		if (CurrentActionState == EMordenActionState::Attacking && ActiveAttackMontage)
		{
			SetAttackWindowActive(bIsCurrentAttackEmpowered
				? Motion->InWindow(ActiveAttackMontage, 0.25f, 0.55f)
				: Motion->InWindow(ActiveAttackMontage, 0.47f, 0.52f));
			if (!bIsCurrentAttackEmpowered && Motion->Montage_GetPosition(ActiveAttackMontage) >= 1.18f)
			{
				Motion->Montage_Stop(0.f, ActiveAttackMontage);
			}
		}
	}
	UpdateSwordTrace();
}

void AProject_MordenCharacter::UpdateRollMovement(float DeltaTime)
{
	//[구르기 상태 확인] 구르는 동안에만 시간을 갱신한다.
	if (CurrentActionState != EMordenActionState::Rolling)
	{
		return;
	}

	RollElapsedTime += DeltaTime;

	const float MoveDuration = FMath::Clamp(
		RollMoveDuration, 0.01f, FMath::Max(RollDuration, 0.01f)
	);

	//[구르기 회복 구간] 이동 시간이 끝나면 수평 이동을 멈춘다.
	if (RollElapsedTime >= MoveDuration && !GetCharacterMovement()->GetRootMotionSource(FName(TEXT("MordenRoll"))).IsValid())
	{
		GetCharacterMovement()->Velocity.X = 0.f;
		GetCharacterMovement()->Velocity.Y = 0.f;

		StopMove();
		ConsumeMovementInputVector();
	}
}

void AProject_MordenCharacter::UpdateAutoCamera(float DeltaTime)
{
	//[자동 회전 조건] 차단 중이거나 컨트롤러가 없거나 대기 중이면 처리하지 않는다.
	if (bAutoCameraBlocked || !GetController() || TimeSinceLookInput < AutoCameraDelay)
	{
		return;
	}

	//[이동 확인] 수직 속도를 제외하고 지면 방향의 이동 속도만 검사한다.
	FVector HorizontalVelocity = GetVelocity();
	HorizontalVelocity.Z = 0.f;

	//[자동 회전 조건] 수평 속도가 100cm/s 미만이면 처리하지 않는다.
	if (HorizontalVelocity.SizeSquared() < FMath::Square(100.f))
	{
		return;
	}

	//[방향 비교] 카메라의 좌우 회전만 사용해 지면 방향을 구한다.
	const FRotator ControlRotation = GetController()->GetControlRotation();
	const FRotator YawRotation(0.f, ControlRotation.Yaw, 0.f);

	const FVector CameraForward = YawRotation.Vector();
	const FVector MoveDirection = HorizontalVelocity.GetSafeNormal();

	//[방향 비교] 두 방향의 내적으로 사이 각도를 계산한다.
	const float DirectionDot = FMath::Clamp(FVector::DotProduct(CameraForward, MoveDirection), -1.f, 1.f);
	const float MoveAngle = FMath::RadiansToDegrees(FMath::Acos(DirectionDot));

	//[회전 강도] 95도까지는 전량 적용하고, 125도에 가까워질수록 약하게 만든다.
	const float FollowWeight = FMath::GetMappedRangeValueClamped(FVector2D(95.f, 125.f), FVector2D(1.f, 0.f), MoveAngle);

	//[목표 회전] 현재 이동 방향을 카메라의 목표 좌우 각도로 사용한다.
	const float TargetYaw = MoveDirection.Rotation().Yaw;
	const float YawDifference = FMath::FindDeltaAngleDegrees(ControlRotation.Yaw, TargetYaw);

	//[프레임 독립 보간] 경과 시간에 따라 따라붙는 비율을 계산한다.
	const float FollowAlpha = 1.f - FMath::Exp(-AutoCameraYawSpeed * FollowWeight * DeltaTime);

	// [회전 속도 제한] 초당 최대 200도까지만 회전한다.
	const float MaxYawStep = 200.f * DeltaTime;
	const float YawStep = FMath::Clamp(YawDifference * FollowAlpha, -MaxYawStep, MaxYawStep);

	// [회전 적용] 위아래 시선은 유지하고 좌우 회전만 변경한다.
	FRotator NewRotation = ControlRotation;
	NewRotation.Yaw = FRotator::NormalizeAxis(ControlRotation.Yaw + YawStep);

	// [카메라 피치 복귀] 이동 중 기본 내려다봄 각도로 부드럽게 돌아간다.
	const float PitchAlpha = 1.f - FMath::Exp(-AutoCameraPitchSpeed * DeltaTime);
	const float PitchDifference = FMath::FindDeltaAngleDegrees(ControlRotation.Pitch, AutoCameraPitch);
	NewRotation.Pitch = FRotator::NormalizeAxis(ControlRotation.Pitch + PitchDifference * PitchAlpha);

	GetController()->SetControlRotation(NewRotation);
}

void AProject_MordenCharacter::StopMove()
{
	//[히트스톱 방향 해제] 방향키를 놓으면 이전 방향을 남기지 않는다.
	HitStopMoveDirection = FVector::ZeroVector;

	//[이동 기준 초기화] 다음 이동 입력에서 현재 카메라 방향을 새 기준으로 사용한다.
	bHasMoveInput = false;
	LastMoveInput = FVector2D::ZeroVector;
}

void AProject_MordenCharacter::SetAutoCameraBlocked(bool bBlocked)
{
	//[자동 카메라 제어] 전달받은 값으로 자동 회전 차단 상태를 갱신한다.
	bAutoCameraBlocked = bBlocked;

	//[자동 카메라 재개] 차단 해재 후에도 대기 시간을 거쳐 부드럽게 재개한다.
	TimeSinceLookInput = 0.f;
}

void AProject_MordenCharacter::UpdateCameraFade()
{
	if (!CameraBoom || !FollowCamera)
	{
		return;
	}

	//[실제 카메라 거리] 높이 오프셋을 포함한 붐 기점과 카메라 사이 거리를 측정한다.
	const FVector BoomOrigin = CameraBoom->GetComponentLocation() + CameraBoom->TargetOffset;
	const float CameraDistance = FVector::Distance(BoomOrigin, FollowCamera->GetComponentLocation());

	//[페이드 판정] 100cm 미만이면 흐리게, 충분히 멀면 완전히 표시한다.
	const float FadeOpacity = CameraDistance < CameraFadeDistance ? CameraFadeMinOpacity : 1.f;

	//[머티리얼 갱신] 캐릭터의 모든 동적 머티리얼에 같은 값을 적용한다.
	for (UMaterialInstanceDynamic* DynamicMaterial : CameraFadeMaterials)
	{
		if (DynamicMaterial)
		{
			DynamicMaterial->SetScalarParameterValue(TEXT("CameraFadeOpacity"), FadeOpacity);
		}
	}
}

EMordenActionState AProject_MordenCharacter::GetCurrentActionState() const
{
	//[행동 상태 조회] 저장된 현재 행동 상태를 호출한 쪽에 전달한다.
	return CurrentActionState;
}

void AProject_MordenCharacter::SetActionState(EMordenActionState NewState)
{
	//[중복 전환 방지] 같은 상태를 다시 지정해도 카메라 대기 시간을 초기화하지 않는다.
	if (CurrentActionState == NewState)
	{
		return;
	}

	//[히트스톱 강제 종료] 피격·사망 등 다른 행동으로 전환되면 예약을 취소한다.
	if (NewState != EMordenActionState::Idle && bIsParryHitStopActive)
	{
		PendingActionAfterHitStop = EMordenActionState::Idle;
		FinishParryHitStop();
	}

	//[패링 동작 종료] 패링 성공·시간 종료·피격·사망으로 상태가 바뀌면 동작을 멈춘다.
	if (CurrentActionState == EMordenActionState::Parrying && NewState != EMordenActionState::Parrying && ParryMontage)
	{
		StopAnimMontage(ParryMontage);
	}

	//[공격 전진 종료] 공격 종료·피격·사망 시 남은 전진을 제거한다.
	if (CurrentActionState == EMordenActionState::Attacking && NewState != EMordenActionState::Attacking)
	{
		StopAttackMovement();
		MordenCombatEffects::Stop(ThrustStreakEffect);
	}

	//[피격 후퇴 종료] 피격 상태가 끝나거나 사망하면 남은 후퇴를 제거한다.
	if (CurrentActionState == EMordenActionState::HitReact && NewState != EMordenActionState::HitReact)
	{
		StopHitReactKnockback();
	}

	//[구르기 종료 정리] 정상 종료·피격·사망 모두 이전 이동 속도로 복원한다.
	if (CurrentActionState == EMordenActionState::Rolling)
	{
		//[구르기 이동 해제] 상태가 끝나면 남아 있는 이동 효과를 제거한다.
		GetCharacterMovement()->RemoveRootMotionSource(FName(TEXT("MordenRoll")));
		RollElapsedTime = 0.f;

		//[구르기 쿨타임 시작] 구르기를 끝낸 시점부터 재사용 시간을 계산한다.
		if (auto* Motion = Cast<UMordenMotion>(GetMesh()->GetAnimInstance())) { Motion->FastCloth(false); }
		NextRollAvailableTime = GetWorld()->GetTimeSeconds() + FMath::Max(RollCooldown, 0.f);

		GetCharacterMovement()->MaxWalkSpeed = SavedWalkSpeedBeforeRoll;
		GetCharacterMovement()->Velocity.X = 0.f;
		GetCharacterMovement()->Velocity.Y = 0.f;

		StopMove();
		ConsumeMovementInputVector();
		RollDirection = FVector::ZeroVector;
	}

	//[행동 상태 변경]
	if (NewState != EMordenActionState::Idle) { bQueuedRiposte = false; }
	CurrentActionState = NewState;
	if (NewState == EMordenActionState::Dead) { MordenCombatEffects::Stop(ThrustReadyEffect); }

	//[기립 예약 취소] 피격·사망 등 다른 상태로 바뀌면 예약 행동을 지운다.
	if (NewState != EMordenActionState::Idle)
	{
		GetWorldTimerManager().ClearTimer(StandForActionTimerHandle);
		PendingActionAfterStand = EMordenActionState::Idle;
		PendingRollDirection = FVector::ZeroVector;
		bIsStandingForAction = false;
	}

	//[강화 공격 정리] 공격 상태를 벗어나면 이번 공격의 강화 정보를 지운다.
	if (NewState != EMordenActionState::Attacking)
	{
		bIsCurrentAttackEmpowered = false;
		CurrentEmpoweredAttackTarget.Reset();
	}

	//[공격·패링 이동 정리] 남은 입력과 수평 이동 속도를 제거한다.
	if (NewState == EMordenActionState::Attacking || NewState == EMordenActionState::Parrying)
	{
		StopMove();
		ConsumeMovementInputVector();

		GetCharacterMovement()->Velocity.X = 0.f;
		GetCharacterMovement()->Velocity.Y = 0.f;
	}

	//[공격 판정 정리] 행동 상태가 바뀌면 이전 공격 판정을 끈다.
	bIsAttackWindowActive = false;

	//[패링 판정 정리] 행동 상태가 바뀌면 이전 패링 판정을 끈다.
	bIsParryWindowActive = false;

	//[패링 예약 정리] 이전 판정 타이머가 다음 행동에 영향을 주지 않도록 취소한다.
	GetWorldTimerManager().ClearTimer(ParryWindowTimerHandle);

	//[카메라 연결] 기본 상태가 아닐 때 자동 카메라를 차단한다.
	SetAutoCameraBlocked(CurrentActionState != EMordenActionState::Idle);

	//[앉기 복귀] 행동 종료 후에도 C키를 누르고 있으면 다시 앉는다.
	if (CurrentActionState == EMordenActionState::Idle && bIsCrouchInputHeld && !bIsStandingForAction)
	{
		Crouch();
	}
}

void AProject_MordenCharacter::CloseParryWindow()
{
	//[패링 판정 종료] 성공 판정만 끄고 행동 상태는 변경하지 않는다.
	SetParryWindowActive(false);
}

bool AProject_MordenCharacter::TryParry()
{
	//[패링 성공 조건] 살아 있는 패링 상태의 성공 판정 구간에서만 허용한다.
	if (CurrentHealth <= 0.f || CurrentActionState != EMordenActionState::Parrying || !bIsParryWindowActive)
	{
		return false;
	}

	//[패링 구간 소모] 한 번 성공한 판정 구간은 즉시 닫는다.
	CloseParryWindow();
	GetWorldTimerManager().ClearTimer(ParryWindowTimerHandle);


	return true;
}

bool AProject_MordenCharacter::CanStartAction() const
{
	//[행동 시작 조건] 기본 상태이며 일어서기 준비 중이 아닐 때만 허용한다.
	return CurrentActionState == EMordenActionState::Idle && !bIsStandingForAction && !bIsParryHitStopActive;
}

void AProject_MordenCharacter::FinishAction(EMordenActionState FinishedState)
{
	//[종료 신호 검사] 다른 행동으로 바뀌었거나 사망 상태라면 종료 요청을 무시한다.
	if (CurrentActionState != FinishedState || CurrentActionState == EMordenActionState::Dead)
	{
		return;
	}

	//[기본 상태 복귀] 행동을 마치고 자동 카메라도 다시 허용한다.
	SetActionState(EMordenActionState::Idle);
}

void AProject_MordenCharacter::ScheduleActionEnd(EMordenActionState ActionState, float Duration)
{
	//[행동 종료 예약] 이전 예약이 남아 있으면 취소한다.
	GetWorldTimerManager().ClearTimer(ActionEndTimerHandle);

	//[행동 종료 처리] 캐릭터가 유효할 때만 기억해둔 행동의 종료를 요청한다.
	const FTimerDelegate EndDelegate = FTimerDelegate::CreateWeakLambda(this, [this, ActionState]()
		{
			FinishAction(ActionState);
		});

	//[행동 종료 예약] 지정한 시간 뒤 한 번만 실행한다.
	GetWorldTimerManager().SetTimer(ActionEndTimerHandle, EndDelegate, Duration, false);
}

void AProject_MordenCharacter::OnAttackMontageEnded(UAnimMontage* Montage, bool bInterrupted)
{
	//[공격 종료 확인] 지정한 공격 몽타주의 종료 신호만 처리한다.
	if (Montage != ActiveAttackMontage)
	{
		return;
	}

	//[공격 동작 정리] 종료된 일반·강화 몽타주 참조를 해제한다.
	ActiveAttackMontage = nullptr;

	//[공격 상태 종료] 정상 종료·중단 모두 처리하되 다른 행동이나 사망 상태는 유지한다.
	FinishAction(EMordenActionState::Attacking);
}

void AProject_MordenCharacter::OnHitReactMontageEnded(UAnimMontage* Montage, bool bInterrupted, uint32 Sequence)
{
	//[피격 종료 확인] 이전 피격이 늦게 끝나도 현재 피격을 종료하지 않는다.
	if (Sequence != HitReactSequence || Montage != HitReactMontage)
	{
		return;
	}

	//[피격 상태 종료] 사망 등 다른 상태로 바뀌었다면 기존 종료 검사에서 무시한다.
	FinishAction(EMordenActionState::HitReact);
}

void AProject_MordenCharacter::StartHitReactKnockback(AActor* DamageCauser)
{
	//[시작 조건] 살아 있는 피격 상태에서만 후퇴한다.
	if (CurrentHealth <= 0.f || CurrentActionState != EMordenActionState::HitReact)
	{
		return;
	}

	//[연속 피격 정리] 이전 후퇴를 없애고 새 방향으로 시작한다.
	StopHitReactKnockback();

	//[후퇴 방향] 공격자에게서 멀어지는 수평 방향을 구한다.
	FVector KnockbackDirection = FVector::ZeroVector;

	if (IsValid(DamageCauser) && DamageCauser != this)
	{
		KnockbackDirection = (GetActorLocation() - DamageCauser->GetActorLocation()).GetSafeNormal2D();
	}

	//[방향 보완] 공격자를 알 수 없거나 위치가 같으면 바라보는 방향 뒤로 물러난다.
	if (KnockbackDirection.IsNearlyZero())
	{
		KnockbackDirection = -GetActorForwardVector().GetSafeNormal2D();
	}

	//[후퇴 이동 설정] 거리와 시간으로 일정한 이동 속도를 계산한다.
	const float MoveDuration = FMath::Max(HitReactKnockbackDuration, 0.01f);

	TSharedPtr<FRootMotionSource_ConstantForce> KnockbackMovement = MakeShared<FRootMotionSource_ConstantForce>();

	KnockbackMovement->InstanceName = FName(TEXT("MordenHitReactKnockback"));
	KnockbackMovement->AccumulateMode = ERootMotionAccumulateMode::Override;
	KnockbackMovement->Priority = 600;
	KnockbackMovement->Duration = MoveDuration;
	KnockbackMovement->Force = KnockbackDirection * FMath::Max(HitReactKnockbackDistance, 0.f) / MoveDuration;

	//[마지막 프레임 보정] 남은 시간만큼만 이동하고 수직 이동은 별도로 유지한다.
	KnockbackMovement->Settings.UnSetFlag(ERootMotionSourceSettingsFlags::DisablePartialEndTick);
	KnockbackMovement->Settings.SetFlag(ERootMotionSourceSettingsFlags::IgnoreZAccumulate);

	//[후퇴 종료 속도] 이동이 끝난 뒤 수평으로 미끄러지지 않도록 한다.
	KnockbackMovement->FinishVelocityParams.Mode = ERootMotionFinishVelocityMode::ClampVelocity;
	KnockbackMovement->FinishVelocityParams.ClampVelocity = 0.f;

	GetCharacterMovement()->ApplyRootMotionSource(KnockbackMovement);
}

void AProject_MordenCharacter::StopHitReactKnockback()
{
	//[피격 후퇴 해제] 이전 후퇴 이동 효과를 제거한다.
	GetCharacterMovement()->RemoveRootMotionSource(FName(TEXT("MordenHitReactKnockback")));

	//[잔여 속도 정리] 수직 속도는 유지하고 수평 속도만 없앤다.
	GetCharacterMovement()->Velocity.X = 0.f;
	GetCharacterMovement()->Velocity.Y = 0.f;
}

void AProject_MordenCharacter::SetAttackWindowActive(bool bActive)
{
	//[공격 판정] 공격 상태일 때만 판정 구간을 활성화한다.
	bIsAttackWindowActive = bActive && CurrentActionState == EMordenActionState::Attacking;
}

void AProject_MordenCharacter::SetParryWindowActive(bool bActive)
{
	//[패링 판정 조건] 패링 상태이며 체력이 남아 있을 때만 활성화를 허용한다.
	bIsParryWindowActive = bActive && CurrentActionState == EMordenActionState::Parrying && CurrentHealth > 0.f;
}

void AProject_MordenCharacter::SetSwordTraceComponents(USceneComponent* StartComponent, USceneComponent* EndComponent)
{
	//[검 판정 연결] 전달받은 시작점과 끝점을 저장한다.
	SwordTraceStartComponent = StartComponent;
	SwordTraceEndComponent = EndComponent;
}

void AProject_MordenCharacter::UpdateSwordTrace()
{
	//[검사 조건] 공격 판정 구간이며 양 끝점이 유효할 때만 검사한다.
	if (!bIsAttackWindowActive || !IsValid(SwordTraceStartComponent) || !IsValid(SwordTraceEndComponent))
	{
		return;
	}

	//[검 판정 위치] 손을 따라 움직이는 두 지점의 월드 위치를 가져온다.
	const FVector Start = SwordTraceStartComponent->GetComponentLocation();
	const FVector End = SwordTraceEndComponent->GetComponentLocation();

	//[검 충돌 검사] 반경 5cm로 Visibility 채널을 검사하고 자신은 제외한다.
	FHitResult Hit;
	const TArray<AActor*> ActorsToIgnore;

	auto Trace = [&](FVector A, FVector B)
	{
		return UKismetSystemLibrary::SphereTraceSingle(this, A, B, 5.f, UEngineTypes::ConvertToTraceType(ECC_Visibility),
			false, ActorsToIgnore, EDrawDebugTrace::None, Hit, true);
	};
	if (auto* Motion = Cast<UMordenMotion>(GetMesh()->GetAnimInstance()))
	{
		Motion->SampleBlade(Start, End, Trace);
	}
	else { Trace(Start, End); }
	const bool bHit = Hit.bBlockingHit;

	//[충돌 대상 확인] 유효한 액터에 맞았을 때만 처리한다.
	AActor* HitActor = Hit.GetActor();
	if (!bHit || !IsValid(HitActor))
	{
		return;
	}

	//[넝쿨 공격 조건] 강화 찌르기로 넝쿨을 맞혀도 적중 횟수를 줄이지 않는다.
	if (bIsCurrentAttackEmpowered && HitActor->IsA<AMordenTutorialVine>())
	{
		return;
	}

	//[공격 중복 방지] 이번 공격에서 이미 맞힌 대상이면 건너뛴다.
	const TWeakObjectPtr<AActor> HitActorKey(HitActor);
	if (HitActorsThisAttack.Contains(HitActorKey))
	{
		return;
	}

	//[공격 기록] 처음 맞힌 대상을 기록해 중복 처리를 막는다.
	HitActorsThisAttack.Add(HitActorKey);

	//[강화 대상 확인] 이번 공격이 강화 상태이며 기회를 준 보스에게 맞았는지 검사한다.
	const bool bApplyEmpoweredDamage = bIsCurrentAttackEmpowered && CurrentEmpoweredAttackTarget.IsValid() &&
		HitActor == CurrentEmpoweredAttackTarget.Get();

	//[공격 피해 계산] 해당 보스에게만 기본 피해의 3배를 적용한다.
	const float DamageToApply = AttackDamage * (bApplyEmpoweredDamage ? 3.f : 1.f);

	//[강화 피격 대상 보관] 피해 처리 중 강화 정보가 정리되어도 대상을 유지한다.
	TWeakObjectPtr<AMordenBossCharacter> EmpoweredHitBoss =
		bApplyEmpoweredDamage ? Cast<AMordenBossCharacter>(HitActor) : nullptr;

	//[공격 피해 전달] 실제로 적용된 피해량을 확인한다.
	const float AppliedDamage = UGameplayStatics::ApplyDamage(
		HitActor, DamageToApply, GetController(), this, UDamageType::StaticClass());
	if (AppliedDamage > 0.f && Cast<UMordenMotion>(GetMesh()->GetAnimInstance()))
	{
		if (auto* HitBoss = Cast<AMordenBossCharacter>(HitActor))
		{
			MordenAudio::At(this, bApplyEmpoweredDamage ? TEXT("SFX_Temp_E6_E6_01") : TEXT("SFX_Temp_E4_E4_01"), Hit.ImpactPoint);
			if (auto* Ash = MordenCombatEffects::At(this, TEXT("Combat/Boss/NS_Boss_HitAsh_v07"), Hit.ImpactPoint, false))
			{
				const FVector Normal = (Hit.ImpactPoint - HitBoss->GetMesh()->GetSocketLocation(TEXT("spine_03"))).GetSafeNormal();
				Ash->SetVariableVec3(TEXT("User.HitNormal"), Normal);
				Ash->SetVariableInt(TEXT("User.SparkCountA"), 5);
				Ash->SetVariableInt(TEXT("User.SparkCountB"), 3);
				Ash->SetVariableInt(TEXT("User.ShardCountA"), 21);
				Ash->SetVariableInt(TEXT("User.ShardCountB"), 15);
				Ash->SetVariableInt(TEXT("User.DustCount"), 1);
				Ash->SetVariableVec2(TEXT("User.SparkSizeA"), FVector2D(0.9,11));
				Ash->SetVariableVec2(TEXT("User.SparkSizeB"), FVector2D(0.8,10));
				Ash->Activate(true);
			}
		}
	}

	//[강화 피격 반응] 강화 피해가 실제 적용된 보스에게만 반응을 요청한다.
	if (AppliedDamage > 0.f && EmpoweredHitBoss.IsValid())
	{
		EmpoweredHitBoss->ReactToEmpoweredThrust();
	}
}

void AProject_MordenCharacter::ReactToTutorialRockfall()
{
	//[낙석 피격 조건] 사망했거나 구르기 중이면 낙석 반응을 실행하지 않는다.
	if (CurrentHealth <= 0.f || CurrentActionState == EMordenActionState::Dead || CurrentActionState == EMordenActionState::Rolling)
	{
		return;
	}

	//[낙석 후퇴 방향] 공격자를 넘기지 않아 캐릭터가 바라보는 방향의 뒤로 물러난다.
	BeginHitReaction(nullptr);
}

void AProject_MordenCharacter::BeginHitReaction(AActor* DamageCauser)
{
	//[피격 상태] 체력이 남아 있으면 피격 반응 상태로 전환한다.
	SetActionState(EMordenActionState::HitReact);

	//[피격 이동 정리] 이동 기준과 누적 입력을 비우고 현재 이동을 멈춘다.
	StopMove();
	ConsumeMovementInputVector();
	GetCharacterMovement()->StopMovementImmediately();

	//[피격 점프 정리] 누르고 있던 점프 요청을 해제한다.
	StopJumping();

	//[피격 후퇴 시작] 피해를 준 대상에게서 멀어지는 방향으로 밀려난다.
	StartHitReactKnockback(DamageCauser);

	//[피격 행동 정리] 이전 행동의 종료 예약과 타격 기록을 제거한다.
	GetWorldTimerManager().ClearTimer(ActionEndTimerHandle);
	HitActorsThisAttack.Reset();

	//[피격 공격 중단] 현재 재생 중인 일반·강화 공격을 멈춘다.
	if (ActiveAttackMontage)
	{
		StopAnimMontage(ActiveAttackMontage);
	}

	//[피격 재생 준비] 메시의 애니메이션 인스턴스를 가져온다.
	UAnimInstance* AnimInstance = GetMesh() ? GetMesh()->GetAnimInstance() : nullptr;

	if (AnimInstance && HitReactMontage)
	{
		//[연속 피격] 이전 재생의 종료 신호가 도착하기 전에 새 번호를 발급한다.
		const uint32 Sequence = ++HitReactSequence;

		//[피격 재생] 재생에 성공하면 실제 종료 신호를 연결한다.
		if (AnimInstance->Montage_Play(HitReactMontage) > 0.f)
		{
			FOnMontageEnded EndDelegate;
			EndDelegate.BindUObject(this, &AProject_MordenCharacter::OnHitReactMontageEnded, Sequence);

			AnimInstance->Montage_SetEndDelegate(EndDelegate, HitReactMontage);
		}
		else
		{
			// [재생 실패 복구] 피격 상태에 갇히지 않도록 종료한다.
			FinishAction(EMordenActionState::HitReact);
		}
	}
	else
	{
		// [피격 동작 누락] 몽타주나 애니메이션 인스턴스가 없으면 상태를 복구한다.
		FinishAction(EMordenActionState::HitReact);
	}
}

float AProject_MordenCharacter::TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	//[피해 조건] 사망했거나 유효한 양수 피해가 아니면 무시한다.
	if (CurrentActionState == EMordenActionState::Dead || CurrentHealth <= 0.f || !FMath::IsFinite(DamageAmount) || DamageAmount <= 0.f)
	{
		return 0.f;
	}

	//[구르기 무적] 이동·회복 구간 모두 피해와 피격 반응을 막는다.
	if (CurrentActionState == EMordenActionState::Rolling)
	{
		return 0.f;
	}

	//[체력 감소] 남은 체력을 초과하지 않는 만큼 피해를 적용한다.
	const float AppliedDamage = FMath::Min(DamageAmount, CurrentHealth);
	CurrentHealth -= AppliedDamage;

	//[플레이어 사망] 체력이 소진되면 피해 이벤트를 알리기 전에 사망 상태로 전환한다.
	if (CurrentHealth <= 0.f)
	{
		//[사망 시 강화 기회 정리] 보스의 패링 반응 종료를 기다리지 않고 기회와 대상 참조를 해제한다.
		bHasEmpoweredThrustOpportunity = false;
		EmpoweredThrustTarget.Reset();
		SetActionState(EMordenActionState::Dead);
		check(!bHasEmpoweredThrustOpportunity && !EmpoweredThrustTarget.IsValid() && !CurrentEmpoweredAttackTarget.IsValid());

		//[사망 행동 정리] 예약된 행동 종료와 이전 타격 기록을 제거한다.
		GetWorldTimerManager().ClearTimer(ActionEndTimerHandle);
		HitActorsThisAttack.Reset();

		//[사망 이동 정리] 저장된 이동 입력을 비우고 캐릭터 이동을 중지한다.
		StopMove();
		GetCharacterMovement()->StopMovementImmediately();
		GetCharacterMovement()->DisableMovement();

		//[현재 공격 중단] 일반·강화 중 실제로 재생 중인 공격을 멈춘다.
		if (ActiveAttackMontage)
		{
			StopAnimMontage(ActiveAttackMontage);
		}

		//[사망 피격 정리] 재생 중인 피격 몽타주도 중단한다.
		if (HitReactMontage)
		{
			StopAnimMontage(HitReactMontage);
		}

		//[사망 동작] 공격·피격 동작을 정리한 뒤 사망 몽타주를 재생한다.
		UAnimInstance* AnimInstance = GetMesh() ? GetMesh()->GetAnimInstance() : nullptr;

		if (AnimInstance && DeathMontage)
		{
			AnimInstance->Montage_Play(DeathMontage);
		}

		//[사망 진행 알림] 사망 동작 후 재도전 화면으로 넘어가도록 요청한다.
		AProject_MordenGameMode* GameMode = Cast<AProject_MordenGameMode>(UGameplayStatics::GetGameMode(this));

		if (IsValid(GameMode))
		{
			GameMode->HandlePlayerDeath();
		}
	}
	else
	{
		BeginHitReaction(DamageCauser);
	}

	//[피해 알림] 부모의 기본 피해 처리와 블루프린트 이벤트를 실행한다.
	Super::TakeDamage(AppliedDamage, DamageEvent, EventInstigator, DamageCauser);


	//[피해 결과] 실제로 차감한 피해량을 반환한다.
	return AppliedDamage;
}

void AProject_MordenCharacter::ClearEmpoweredThrustOpportunity(AMordenBossCharacter* Boss)
{
	//[만료 대상 확인] 현재 기회를 부여한 보스의 종료 신호만 처리한다.
	if (EmpoweredThrustTarget.Get() != Boss)
	{
		return;
	}

	//[강화 기회 만료] 사용하지 않은 기회와 대상 참조를 함께 정리한다.
	bHasEmpoweredThrustOpportunity = false;
	EmpoweredThrustTarget.Reset();
	MordenCombatEffects::Stop(ThrustReadyEffect);
	bThrustReadyEffectRequested = false;
}

void AProject_MordenCharacter::StartParryHitStop(AMordenBossCharacter* Boss)
{
	//[시작 조건] 유효한 대상과 양수 정지 시간이 있을 때만 시작한다.
	if (!IsValid(Boss) || CurrentHealth <= 0.f
		|| bIsParryHitStopActive || ParryHitStopDuration <= 0.f)
	{
		return;
	}

	bIsParryHitStopActive = true;
	ParryHitStopTarget = Boss;
	PendingActionAfterHitStop = EMordenActionState::Idle;

	//[이동 정지] 정지 전에 남아 있던 입력과 수평 속도를 없앤다.
	StopMove();
	ConsumeMovementInputVector();
	StopJumping();
	GetCharacterMovement()->Velocity.X = 0.f;
	GetCharacterMovement()->Velocity.Y = 0.f;

	//[애니메이션 정지] 기존 상태를 보관한다.
	if (GetMesh())
	{
		bSavedPauseAnimsBeforeHitStop = GetMesh()->bPauseAnims;
		GetMesh()->bPauseAnims = true;
	}

	//[보스 정지] 성공 반응 중인 보스도 함께 멈춘다.
	Boss->StartParryHitStop();

	//[종료 예약] 월드 시간 기준으로 정지를 해제한다.
	GetWorldTimerManager().SetTimer(
		ParryHitStopTimerHandle,
		this,
		&AProject_MordenCharacter::FinishParryHitStop,
		ParryHitStopDuration,
		false
	);
}

void AProject_MordenCharacter::FinishParryHitStop()
{
	//[중복 종료 방지] 이미 정지가 끝났으면 처리하지 않는다.
	if (!bIsParryHitStopActive)
	{
		return;
	}

	GetWorldTimerManager().ClearTimer(ParryHitStopTimerHandle);
	bIsParryHitStopActive = false;

	//[플레이어 복원] 애니메이션을 정지 전 상태로 돌린다.
	if (GetMesh())
	{
		GetMesh()->bPauseAnims = bSavedPauseAnimsBeforeHitStop;
	}

	//[보스 복원] 대상이 남아 있으면 함께 정지를 해제한다.
	if (ParryHitStopTarget.IsValid())
	{
		ParryHitStopTarget->FinishParryHitStop();
	}
	ParryHitStopTarget.Reset();

	//[예약 입력 꺼내기] 이번 정지 중 저장한 행동을 한 번만 처리한다.
	const EMordenActionState RequestedAction = PendingActionAfterHitStop;
	PendingActionAfterHitStop = EMordenActionState::Idle;

	HitStopMoveDirection = FVector::ZeroVector;

	if (!CanStartAction())
	{
		PendingRollDirection = FVector::ZeroVector;
		return;
	}

	switch (RequestedAction)
	{
	case EMordenActionState::Attacking:
		StartAttack();
		break;

	case EMordenActionState::Parrying:
		StartParry();
		break;

	case EMordenActionState::Rolling:
		StartRoll();
		break;

	default:
		break;
	}

	//[예약 방향 정리] 행동이 시작되지 않았을 때도 이전 방향을 남기지 않는다.
	PendingRollDirection = FVector::ZeroVector;
}

bool AProject_MordenCharacter::TryQueueActionDuringHitStop(EMordenActionState RequestedAction)
{
	//[일반 입력] 히트스톱 중이 아니면 기존 행동 처리를 계속한다.
	if (!bIsParryHitStopActive)
	{
		return false;
	}

	//[예약 입력] 행동 가능한 상태에서 처음 입력한 행동 하나만 보관한다.
	if (CurrentHealth > 0.f	&& CurrentActionState == EMordenActionState::Idle && PendingActionAfterHitStop == EMordenActionState::Idle)
	{
		PendingActionAfterHitStop = RequestedAction;

		//[구르기 방향 예약] 버튼을 누른 순간의 방향을 고정한다.
		if (RequestedAction == EMordenActionState::Rolling)
		{
			PendingRollDirection = HitStopMoveDirection.IsNearlyZero()
				? GetActorForwardVector().GetSafeNormal2D()
				: HitStopMoveDirection;
		}
	}

	//[즉시 실행 차단] 정지가 끝날 때까지 실제 행동은 시작하지 않는다.
	return true;
}

void AProject_MordenCharacter::GrantEmpoweredThrustOpportunity(AMordenBossCharacter* Boss)
{
	//[기회 부여 조건] 유효한 보스이며 살아 있는 패링 상태에서만 받는다.
	if (!IsValid(Boss) || CurrentHealth <= 0.f || CurrentActionState != EMordenActionState::Parrying)
	{
		return;
	}

	//[강화 기회 부여] 횟수를 누적하지 않고 해당 보스에 대한 기회 하나만 기록한다.
	EmpoweredThrustTarget = Boss;
	bHasEmpoweredThrustOpportunity = true;

	//[패링 성공 후 조작] 기존 패링 종료 예약을 취소하고 반격을 시작할 수 있게 한다.
	GetWorldTimerManager().ClearTimer(ActionEndTimerHandle);
	FinishAction(EMordenActionState::Parrying);

	//[패링 성공 히트스톱] 반격 가능한 상태로 전환한 뒤 두 캐릭터를 잠시 멈춘다.
	StartParryHitStop(Boss);
}