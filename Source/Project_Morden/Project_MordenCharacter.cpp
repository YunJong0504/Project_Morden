// Copyright Epic Games, Inc. All Rights Reserved.

#include "Project_MordenCharacter.h"
#include "Engine/Engine.h"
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
	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent)) {
		
		// Jumping
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Started, this, &ACharacter::Jump);
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Completed, this, &ACharacter::StopJumping);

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
	if (GetController() != nullptr)
	{
		// find out which way is forward
		const FRotator Rotation = GetController()->GetControlRotation();
		const FRotator YawRotation(0, Rotation.Yaw, 0);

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
	if (GetController() != nullptr)
	{
		// add yaw and pitch input to controller
		AddControllerYawInput(Yaw);
		AddControllerPitchInput(Pitch);
	}
}

void AProject_MordenCharacter::DoJumpStart()
{
	// signal the character to jump
	Jump();
}

void AProject_MordenCharacter::DoJumpEnd()
{
	// signal the character to stop jumping
	StopJumping();
}

void AProject_MordenCharacter::ShowLearningMessage()
{
	//[C++ 연동 실습] 엔진이 유효할 때 확인 문구를 5초간 표시한다.
	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Green, TEXT("C++ to Blueprint : OK"));
	}
}

void AProject_MordenCharacter::BeginPlay()
{
	//[체력 검증] 최대 체력이 최소 1 이상이 되도록 보정한다.
	MaxHealth = FMath::Max(MaxHealth, 1.f);

	//[체력 초기화] 검증된 최대 체력으로 현재 체력을 채운다.
	CurrentHealth = MaxHealth;

	//[시작 처리] 체력 초기화 후 부모의 시작 처리를 실행한다.
	Super::BeginPlay();
}

void AProject_MordenCharacter::StartCrouch()
{
	//[앉기 시작] 캐릭터 이동 컴포넌트에 앉기를 요청한다.
	Crouch();
}

void AProject_MordenCharacter::StopCrouch()
{
	//[앉기 종료] 키를 놓으면 일어서기를 요청한다.
	UnCrouch();
}

void AProject_MordenCharacter::StartRoll()
{
	//[구르기 입력 확인] 실제 구르기 구현 전에 입력 연결을 확인한다.
	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(-1, 2.f, FColor::Yellow, TEXT("Roll Input : OK"));
	}
}

void AProject_MordenCharacter::StartAttack()
{
	//[공격 입력 확인] 실제 공격 동작과 판정은 이후에 구현한다.
	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(-1, 2.f, FColor::Red, TEXT("Attack Input : OK"));
	}
}

void AProject_MordenCharacter::StartParry()
{
	//[패링 입력 확인] 실제 패링 동작과 판정은 이후에 구현한다.
	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(-1, 2.f, FColor::Cyan, TEXT("Parry Input : OK"));
	}
}