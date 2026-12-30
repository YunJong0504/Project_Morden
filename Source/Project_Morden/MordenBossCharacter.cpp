// Fill out your copyright notice in the Description page of Project Settings.


#include "MordenBossCharacter.h"
#include "MordenMotion.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "MordenCombatEffects.h"
#include "MordenAudio.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Components/SkinnedMeshComponent.h"
#include "Sound/SoundBase.h"
#include "Components/CapsuleComponent.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "AlphaBlend.h"
#include "Components/SkeletalMeshComponent.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/DamageType.h"
#include "Project_MordenCharacter.h"
#include "Project_MordenGameMode.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/SceneComponent.h"

AMordenBossCharacter::AMordenBossCharacter()
{
 	// Set this character to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

    //[보스 이동 제어] 배치되거나 생성된 보스에 AI 컨트롤러를 자동 연결한다.
    AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;

    //[보스 접근 속도] 초당 172cm로 접근한다.
    GetCharacterMovement()->MaxWalkSpeed = 172.f;

    //[보스 회전 제어] 컨트롤러·이동 방향에 의한 자동 회전을 끈다.
    bUseControllerRotationYaw = false;
    GetCharacterMovement()->bOrientRotationToMovement = false;
    GetCharacterMovement()->bUseControllerDesiredRotation = false;

    //[보스 피격 충돌] 검의 Visibility 검사에 캡슐이 감지되도록 설정한다.
    GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);

    //[보스 카메라 충돌] 몸과 공격 동작이 플레이어 카메라를 밀어 당기지 않도록 한다.
    GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
    GetMesh()->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
}

void AMordenBossCharacter::SetSwordTraceComponents(USceneComponent* StartComponent, USceneComponent* EndComponent)
{
    //[검 판정 위치 저장] 블루프린트에서 전달받은 컴포넌트 보관한다.
    SwordTraceStartComponent = StartComponent;
    SwordTraceEndComponent = EndComponent;
}

void AMordenBossCharacter::BeginPlay()
{
	//[보스 체력 초기화] 최대 체력을 보정하고 시작 체력으로 설정한다.
	MaxHealth = FMath::Max(MaxHealth, 1.f);
	CurrentHealth = MaxHealth;

	Super::BeginPlay();
    if (auto* Motion = UMordenMotion::Apply(this, true))
    {
        AttackMontage = Motion->Clip(TEXT("Attack"));
        ParryReactMontage = Motion->Clip(TEXT("Parry"));
        EmpoweredHitReactMontage = Motion->Clip(TEXT("Hit"));
        ApproachStopDistance = 219.f;
        AttackStartDistance = 225.f;
        DashRecoveryDuration = 1.2f;
    }
	
    //[추적 대상 초기화] 첫 번째 플레이어 캐릭터를 보스의 추적 대상으로 기록한다.
    TargetPlayer = Cast<AProject_MordenCharacter>(UGameplayStatics::GetPlayerCharacter(this, 0));
}

void AMordenBossCharacter::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	StopDashEffects();
	MordenCombatEffects::Stop(DeathAshEffect);
	Super::EndPlay(EndPlayReason);
}

void AMordenBossCharacter::StartDashTelegraphEffect()
{
	bTelegraphEffectStarted = true;
	if (!Cast<UMordenMotion>(GetMesh()->GetAnimInstance()) || !IsValid(SwordTraceStartComponent)) { return; }
	//[검 기준 예고] 매번 현재 검 컴포넌트를 찾아 사용자 조정 각도를 그대로 따라간다.
	auto* Sword = SwordTraceStartComponent->GetAttachParent();
	DashTelegraphEffect = MordenCombatEffects::Attached(TEXT("Combat/Boss/NS_Boss_DashTelegraph_v10"), Sword, FVector(0, 0, -10), false);
	if (DashTelegraphEffect)
	{
		DashTelegraphEffect->SetVariableFloat(TEXT("User.TelegraphTime"), 0.6f);
		DashTelegraphEffect->SetVariableFloat(TEXT("User.Intensity"), 1.f);
		DashTelegraphEffect->SetVariableFloat(TEXT("User.DarkAlpha"), 0.75f);
		DashTelegraphEffect->SetVariableVec2(TEXT("User.DarkSize"), FVector2D(150,150));
		DashTelegraphEffect->SetVariableVec2(TEXT("User.BladeSize"), FVector2D(26,138));
		DashTelegraphEffect->SetVariableVec2(TEXT("User.HaloSize"), FVector2D(7,42));
		DashTelegraphEffect->SetVariableVec2(TEXT("User.RaySize"), FVector2D(6,90));
		DashTelegraphEffect->Activate(true);
	}
}

void AMordenBossCharacter::StopDashEffects()
{
	MordenCombatEffects::Stop(DashTelegraphEffect);
	MordenCombatEffects::Stop(DashTrailEffect);
	bTelegraphEffectStarted = false;
}

void AMordenBossCharacter::BeginDeathDissolve()
{
	//[재질 대응] 기존 슬롯의 재질 이름으로 같은 외형의 전달 사라짐 재질을 선택한다.
	static const TMap<FName, FString> MaterialNames = {
		{TEXT("MIS_MI_d3_ArmL"), TEXT("d3_ArmL")},
		{TEXT("MIS_MI_d3_ArmR"), TEXT("d3_ArmR")},
		{TEXT("MIS_MI_d3_Chest"), TEXT("d3_Chest")},
		{TEXT("MIS_MI_d3_Head"), TEXT("d3_Head")},
		{TEXT("MIS_MI_d3_Legs"), TEXT("d3_Legs")},
		{TEXT("MIS_MI_d3_Skirt"), TEXT("d3_Skirt")},
		{TEXT("MIS_MI_d3v4_Pauldron_S179"), TEXT("d3v4_Pauldron_S179")},
		{TEXT("MI2S_Mesh_v42q_ai3d_part_0_material_033"), TEXT("MI2S_Mesh_v42q_AI3D_part_0_material_033")},
		{TEXT("MI2S_Mesh_v42q_ai3d_part_6_material_032"), TEXT("MI2S_Mesh_v42q_AI3D_part_6_material_032")},
		{TEXT("MI_d3_Skin"), TEXT("MI_d3_Skin")},
		{TEXT("M_S197_Tabard"), TEXT("S197_Tabard")},
		{TEXT("M_S207_Chain"), TEXT("S207_Chain")},
		{TEXT("M_S207_Cloak"), TEXT("S207_Cloak")}
	};
	for (auto* Component : TInlineComponentArray<USkinnedMeshComponent*>(this))
	{
		for (int32 Slot = 0; Slot < Component->GetNumMaterials(); ++Slot)
		{
			auto* Original = Component->GetMaterial(Slot);
			// 숨겨진 원본 망토 슬롯은 그대로 두고 실제 몸과 천의 재질만 전환한다.
			const FString* Name = Original ? MaterialNames.Find(Original->GetFName()) : nullptr;
			if (!Name) { continue; }
			const FString AssetName = TEXT("M_Morden_AI3D_") + *Name + TEXT("_Dissolve_v04");
			const FString Path = TEXT("/Game/ProjectMorden/VFX/Combat/Boss/Dissolve/") + AssetName + TEXT(".") + AssetName;
			auto* Base = LoadObject<UMaterialInterface>(nullptr, *Path);
			if (!Base) { continue; }
			if (auto* Material = Component->CreateDynamicMaterialInstance(Slot, Base))
			{
				Material->SetScalarParameterValue(TEXT("Dissolve"), 0.f);
				Material->SetScalarParameterValue(TEXT("DissolveEdgeWidth"), 0.0425f);
				Material->SetScalarParameterValue(TEXT("DissolveEdgeDarken"), 0.85f);
				const FLinearColor AshColor(0.022f, 0.022f, 0.025f);
				Material->SetVectorParameterValue(TEXT("DissolveAshColor"), AshColor);
				Material->SetVectorParameterValue(TEXT("DissolveEmberColor"), AshColor);
				Material->SetVectorParameterValue(TEXT("DissolveRimColor"), FLinearColor::Black);
				DeathDissolveMaterials.Add(Material);
			}
		}
	}
	MordenAudio::At(this, TEXT("SW_ASH_AshDrift_S260"), GetMesh()->GetSocketLocation(TEXT("spine_03")));
	DeathAshEffect = MordenCombatEffects::At(this, TEXT("Combat/Boss/NS_Cine_BossAshDissolve_v14"),
		GetMesh()->GetSocketLocation(TEXT("spine_03")));
}

void AMordenBossCharacter::UpdateDeathDissolve(float DeltaTime)
{
	if (DeathDissolveElapsed < 0.f || DeathDissolveProgress >= 1.f) { return; }
	const float Previous = DeathDissolveElapsed;
	DeathDissolveElapsed += DeltaTime;
	if (DeathDissolveElapsed < 2.9f) { return; }
	if (Previous < 2.9f) { BeginDeathDissolve(); }
	DeathDissolveProgress = FMath::Clamp((DeathDissolveElapsed - 2.9f) / 2.2f, 0.f, 1.f);
	for (UMaterialInstanceDynamic* Material : DeathDissolveMaterials)
	{
		if (Material) { Material->SetScalarParameterValue(TEXT("Dissolve"), DeathDissolveProgress); }
	}
	if (DeathDissolveProgress >= 1.f)
	{
		//[사라짐 완료] 검은 이후 컷씬의 인계 대상이라 몸과 천만 숨긴다.
		for (auto* Component : TInlineComponentArray<USkinnedMeshComponent*>(this)) { Component->SetVisibility(false, false); }
		MordenCombatEffects::Stop(DeathAshEffect);
	}
}

void AMordenBossCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	UpdateDeathDissolve(DeltaTime);

    //[보스 진행 단계 제한] 첫 패링과 일반 전투에서만 행동을 갱신한다.
    AProject_MordenGameMode* GameMode =
        Cast<AProject_MordenGameMode>(UGameplayStatics::GetGameMode(this));

    if (!IsValid(GameMode)
        || (GameMode->GetCurrentPhase() != EMordenGamePhase::FirstParry
            && GameMode->GetCurrentPhase() != EMordenGamePhase::Combat))
    {
        GetCharacterMovement()->StopMovementImmediately();
        ConsumeMovementInputVector();
        bIsAttackWindowActive = false;
        RetreatRemaining = 0.f;
        StopDashEffects();
        return;
    }

    //[히트스톱 유지] 정지 중에는 이동과 전투 판단을 갱신하지 않는다.
    if (bIsParryHitStopActive)
    {
        GetCharacterMovement()->StopMovementImmediately();
        ConsumeMovementInputVector();
        return;
    }

    //[보스 돌진 진행] 돌진 단계와 이동을 갱신한다.
    UpdateDash(DeltaTime);

    //[보스 자동 평타] 대기 시간과 거리를 확인해 공격을 시작한다.
    UpdateAutoAttack(DeltaTime);
    
    //[보스 접근] 현재 상태와 거리에 따라 플레이어에게 접근한다.
    UpdateApproach(DeltaTime);

    //[보스 공격 검사] 매 프레임 활성 구간을 확인하고 주먹 충돌을 검사한다.
    if (auto* Motion = Cast<UMordenMotion>(GetMesh()->GetAnimInstance()))
    {
        if (bIsAttacking)
        {
            SetAttackWindowActive(Motion->InWindow(AttackMontage, 0.94f, 1.04f));
        }
        else if (!bIsDead && !bIsParryReacting && !bIsEmpoweredHitReacting && CurrentDashState == EMordenDashState::None)
        {
            Motion->UpdateMovement(this);
        }
    }
    UpdateAttackTrace();
}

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

    //[돌진 중 무적] 실제 돌진 이동 구간에서는 피해를 무시한다.
    if (CurrentDashState == EMordenDashState::Dashing)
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

        //[사망 시 돌진 정리] 돌진 이동을 멈추고 기존 속도와 돌진 상태를 복원한다.
        FinishDash();

        //[사망 반응 정리] 반응 상태와 플레이어에게 부여한 강화 기회를 함께 정리한다.
        FinishParryReaction();

        //[사망 시 강화 피격 정리] 반응 상태를 풀고 재생 중인 동작을 멈춘다.
        FinishEmpoweredHitReaction();

        if (EmpoweredHitReactMontage)
        {
            StopAnimMontage(EmpoweredHitReactMontage);
        }
		
        //[사망 반응 중단] 재생 중인 패링 반응 몽타주를 멈춘다.
        if (ParryReactMontage)
        {
            StopAnimMontage(ParryReactMontage);
        }

        //[사망 판정 정리] 몽타주 종료 신호보다 먼저 공격 판정을 끈다.
        bIsAttackWindowActive = false;

        //[보스 사망 공격 정리] 새 공격을 막고 재생 중인 공격도 중단한다.
		bIsAttacking = false;

        if (AttackMontage)
        {
			StopAnimMontage(AttackMontage);
        }

        if (auto* Motion = Cast<UMordenMotion>(GetMesh()->GetAnimInstance()))
        {
            Motion->Play(TEXT("Death"));
            DeathDissolveElapsed = 0.f;
            MordenAudio::At(this, TEXT("SFX_Temp_G1_G1_01"), GetActorLocation());
        }
        //[보스 처치 알림] 사망 정리가 끝나면 게임모드에 엔딩 전환을 요청한다.
        AProject_MordenGameMode* GameMode = Cast<AProject_MordenGameMode>(UGameplayStatics::GetGameMode(this));

        if (IsValid(GameMode))
        {
            GameMode->HandleBossDefeated();
        }
    }

    //[피해 알림] 부모의 기본 피해 처리와 블루프린트 이벤트를 실행한다.
    Super::TakeDamage(AppliedDamage, DamageEvent, EventInstigator, DamageCauser);


    //[피해 결과] 실제로 차감한 피해량을 반환한다.
    return AppliedDamage;
}

void AMordenBossCharacter::StartAttack()
{
    //[평타 단계 확인] 첫 패링과 일반 전투에서만 평타를 시작한다.
    AProject_MordenGameMode* GameMode = Cast<AProject_MordenGameMode>(UGameplayStatics::GetGameMode(this));

    if (!IsValid(GameMode) || (GameMode->GetCurrentPhase() != EMordenGamePhase::FirstParry
            && GameMode->GetCurrentPhase() != EMordenGamePhase::Combat))
    {
        return;
    }

    //[공격 조건] 사망·공격·패링 반응 중이거나 몽타주가 없으면 시작하지 않는다.
    if (bIsDead || bIsAttacking || bIsParryReacting || bIsEmpoweredHitReacting
        || CurrentDashState != EMordenDashState::None || !AttackMontage)
    {
        return;
    }

    //[근접 평타] 1.4m 이내라면 공격을 예약하고 먼저 거리를 확보한다.
    if (RetreatRemaining > 0.f) { return; }
    if (TargetPlayer.IsValid() && FVector::DistSquared2D(GetActorLocation(), TargetPlayer->GetActorLocation()) <= FMath::Square(140.f))
    {
        RetreatRemaining = 0.8f;
        bIsAttackWindowActive = false;
        GetCharacterMovement()->StopMovementImmediately();
        ConsumeMovementInputVector();
        return;
    }
    PlayBasicAttack();
}

void AMordenBossCharacter::PlayBasicAttack()
{
    UAnimInstance* AnimInstance = GetMesh() ? GetMesh()->GetAnimInstance() : nullptr;
    if (!AnimInstance || !AttackMontage) { return; }

    //[공격 판정 준비] 새 공격은 판정이 꺼진 상태로 시작한다.
    bIsAttackWindowActive = false;

    //[보스 공격 기록 초기화] 새 공격마다 이전에 맞힌 대상 기록을 비운다.
    HitActorsThisAttack.Reset();

    //[공격 재생] 재생에 실패하면 공격 상태를 복구한다.
    bIsAttacking = true;

    if (auto* Motion = Cast<UMordenMotion>(AnimInstance)) { Motion->ResetWindow(); }
    //[첫 패링 연결] 컷씬의 바닥찍기 18장(0.3초)에서 실제 공격을 이어 재생한다.
    const auto* GameMode = Cast<AProject_MordenGameMode>(UGameplayStatics::GetGameMode(this));
    const bool bFirstParry = GameMode && GameMode->GetCurrentPhase() == EMordenGamePhase::FirstParry
        && GetWorld()->GetMapName().EndsWith(TEXT("L_Morden_Main"));
    const float Played = bFirstParry
        ? AnimInstance->Montage_PlayWithBlendIn(AttackMontage, FAlphaBlendArgs(0.f),
            1.f, EMontagePlayReturnType::MontageLength, 0.3f)
        : AnimInstance->Montage_Play(AttackMontage);
    if (Played <= 0.f)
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

    //[다음 공격 대기] 공격 동작이 끝나거나 중단되면 대기 시간을 설정한다.
    AttackWaitRemaining = FMath::Max(AttackWaitDuration, 0.01f);

    //[첫 패링 실패 확인] 패링 반응 없이 첫 공격이 끝났으면 재도전으로 전환한다.
    AProject_MordenGameMode* GameMode = Cast<AProject_MordenGameMode>(UGameplayStatics::GetGameMode(this));

    if (!bIsDead && !bIsParryReacting && !bIsEmpoweredHitReacting && IsValid(GameMode)
        && GameMode->GetCurrentPhase() == EMordenGamePhase::FirstParry)
    {
        GameMode->HandleFirstParryFailure();
    }
}

void AMordenBossCharacter::SetAttackWindowActive(bool bActive)
{
    //[보스 공격 판정] 공격 중이며 사망하지 않았을 대만 활성화를 허용한다.
    bIsAttackWindowActive = bActive && bIsAttacking && !bIsDead;
}

void AMordenBossCharacter::UpdateAttackTrace()
{
    //[검사 조건] 살아 있는 보스의 공격 판정 구간에서만 검사한다.
    if (bIsDead || !bIsAttacking || !bIsAttackWindowActive || !IsValid(SwordTraceStartComponent) || !IsValid(SwordTraceEndComponent))
    {
        return;
    }

    //[검 판정 위치] 칼날 시작점과 끝점의 월드 위치를 가져온다.
    const FVector TraceStart = SwordTraceStartComponent->GetComponentLocation();
    const FVector TraceEnd = SwordTraceEndComponent->GetComponentLocation();

    TArray<TEnumAsByte<EObjectTypeQuery>> ObjectTypes;
    ObjectTypes.Add(UEngineTypes::ConvertToObjectType(ECC_Pawn));

    TArray<AActor*> ActorsToIgnore;
    ActorsToIgnore.Add(this);

    //[칼날 범위 검사] 시작점부터 끝점까지 반경 5cm의 구를 이동시켜 검사한다.
    TArray<FHitResult> HitResults;

    auto Trace = [&](FVector A, FVector B)
    {
        return UKismetSystemLibrary::SphereTraceMultiForObjects(this, A, B, 5.f, ObjectTypes, false,
            ActorsToIgnore, EDrawDebugTrace::None, HitResults, true);
    };
    if (auto* Motion = Cast<UMordenMotion>(GetMesh()->GetAnimInstance()))
    {
        Motion->SampleBlade(TraceStart, TraceEnd, Trace);
    }
    else { Trace(TraceStart, TraceEnd); }

    //[피해 대상 처리] 칼날에 감지된 대상 중 플레이어만 처리한다.
    for (const FHitResult& Hit : HitResults)
    {
        AActor* HitActor = Hit.GetActor();

        if (!IsValid(HitActor)
            || !HitActor->IsA<AProject_MordenCharacter>())
        {
            continue;
        }

        //[공격 중복 방지] 이번 공격에서 이미 맞힌 대상은 건너뛴다.
        const TWeakObjectPtr<AActor> HitActorKey(HitActor);
        if (HitActorsThisAttack.Contains(HitActorKey))
        {
            continue;
        }

        //[피해 전달] 먼저 기록한 뒤 한 번만 피해를 전달한다.
        HitActorsThisAttack.Add(HitActorKey);

        //[평타 패링 확인] 패링에 성공한 플레이어에게는 피해를 전달하지 않는다.
		AProject_MordenCharacter* Player = Cast<AProject_MordenCharacter>(HitActor);

		if (Player && Player->TryParry())
		{
			//[패링 성공 반응] 보스 공격을 중단하고 이번 검사를 끝낸다.
            if (auto* Motion = Cast<UMordenMotion>(Player->GetMesh()->GetAnimInstance()))
            {
                Motion->Play(TEXT("Recoil"));
                if (auto* Spark = MordenCombatEffects::At(this, TEXT("Combat/Player/NS_Player_ParrySpark_v03"), Hit.ImpactPoint, false))
                {
                    Spark->SetVariableVec3(TEXT("User.SparkDirection"), (TraceEnd - TraceStart).GetSafeNormal2D() * 0.8f + FVector::UpVector * 0.6f);
                    Spark->Activate(true);
                }
            }
            ReactToParry(Player);
            break;
		}

        if (UGameplayStatics::ApplyDamage(HitActor, AttackDamage, GetController(), this, UDamageType::StaticClass()) > 0.f
            && Cast<UMordenMotion>(GetMesh()->GetAnimInstance()))
        {
            auto* Sound = LoadObject<USoundBase>(nullptr, TEXT("/Game/ProjectMorden/Audio/Temp/SW_E9_ParkHit_S260.SW_E9_ParkHit_S260"));
            if (Sound) { UGameplayStatics::PlaySoundAtLocation(this, Sound, Hit.ImpactPoint); }
        }
    }
}

void AMordenBossCharacter::ReactToParry(AProject_MordenCharacter* Player)
{
    //[반응 조건] 사망했거나 이미 패링 반응 중이면 중복 처리하지 않는다.
    if (bIsDead || bIsParryReacting || bIsEmpoweredHitReacting)
	{
		return;
	}

    //[패링 성공 대상] 이번 반응에서 강화 기회를 받을 플레이어를 기록한다.
    ParryingPlayer = Player;

    //[패링 반응 시작] 공격 종료 신호보다 먼저 반응 상태와 판정을 정리한다.
    bIsParryReacting = true;
    bIsAttackWindowActive = false;
    bIsAttacking = false;
    HitActorsThisAttack.Reset();

    //[보스 공격 중단] 패링당한 평타 몽타주를 멈춘다.
    if (AttackMontage)
    {
		StopAnimMontage(AttackMontage);
    }

    //[반응 재생 준비] 메시의 애니메이션 인스턴스를 가져온다.
    UAnimInstance* AnimInstance = GetMesh() ? GetMesh()->GetAnimInstance() : nullptr;

    //[반응 동작 누락] 재생할 수 없으면 반응 상태에 갇히지 않도록 정리한다.
    if (!AnimInstance || !ParryReactMontage)
    {
        FinishParryReaction();
        return;
    }

    //[반응 재생] 재생에 실패하면 상태를 복구한다.
    if (AnimInstance->Montage_Play(ParryReactMontage) <= 0.f)
    {
        FinishParryReaction();
        return;
    }

    //[반응 종료 연결] 고정 시간이 아닌 실제 몽타주 종료 시점에 반응을 끝낸다.
    FOnMontageEnded EndDelegate;
    EndDelegate.BindUObject(this, &AMordenBossCharacter::OnParryReactMontageEnded);

    AnimInstance->Montage_SetEndDelegate(EndDelegate, ParryReactMontage);

    //[강화 기회 부여] 반응 몽타주가 정상 재생된 뒤 플레이어에게 기회를 준다.
    if (ParryingPlayer.IsValid())
    {
        ParryingPlayer->GrantEmpoweredThrustOpportunity(this);

        //[첫 패링 성공 알림] 강화 기회를 준 뒤 일반 전투로 전환한다.
        AProject_MordenGameMode* GameMode = Cast<AProject_MordenGameMode>(UGameplayStatics::GetGameMode(this));

        if (IsValid(GameMode))
        {
            GameMode->HandleFirstParrySuccess();
        }
    }
}

void AMordenBossCharacter::StartParryHitStop()
{
    //[시작 조건] 살아 있는 패링 반응 상태에서 한 번만 시작한다.
    if (bIsDead || !bIsParryReacting || bIsParryHitStopActive)
    {
        return;
    }

    bIsParryHitStopActive = true;

    //[이동 정지] 남은 이동 속도와 입력을 제거한다.
    GetCharacterMovement()->StopMovementImmediately();
    ConsumeMovementInputVector();

    //[애니메이션 정지] 기존 상태를 보관하고 잠시 멈춘다.
    if (GetMesh())
    {
        bSavedPauseAnimsBeforeHitStop = GetMesh()->bPauseAnims;
        GetMesh()->bPauseAnims = true;
    }
}

void AMordenBossCharacter::FinishParryHitStop()
{
    //[중복 종료 방지] 정지 중일 때만 원래 상태로 복원한다.
    if (!bIsParryHitStopActive)
    {
        return;
    }

    bIsParryHitStopActive = false;

    //[애니메이션 복원] 히트스톱 전의 정지 상태로 돌려놓는다.
    if (GetMesh())
    {
        GetMesh()->bPauseAnims = bSavedPauseAnimsBeforeHitStop;
    }
}

void AMordenBossCharacter::FinishEmpoweredHitReaction()
{
    //[중복 종료 방지] 반응 중일 때만 종료 처리한다.
    if (!bIsEmpoweredHitReacting)
    {
        return;
    }

    bIsEmpoweredHitReacting = false;

    //[다음 행동 대기] 살아 있으면 기존 행동 후 대기를 적용한다.
    if (!bIsDead && CurrentHealth > 0.f)
    {
        AttackWaitRemaining = FMath::Max(AttackWaitDuration, 0.01f);
    }
}

void AMordenBossCharacter::ReactToEmpoweredThrust()
{
    //[반응 조건] 살아 있고 돌진 중이 아닐 때 한 번만 시작한다.
    if (bIsDead || CurrentHealth <= 0.f || bIsEmpoweredHitReacting || CurrentDashState != EMordenDashState::None)
    {
        return;
    }

    //[반응 시작] 기존 반응을 정리하기 전에 새 반응 상태를 기록한다.
    bIsEmpoweredHitReacting = true;
    bIsAttackWindowActive = false;
    bIsAttacking = false;
    HitActorsThisAttack.Reset();

    GetCharacterMovement()->StopMovementImmediately();
    ConsumeMovementInputVector();

    //[패링 반응 정리] 히트스톱과 남은 강화 기회를 정리한다.
    FinishParryReaction();

    UAnimInstance* AnimInstance = GetMesh() ? GetMesh()->GetAnimInstance() : nullptr;

    if (!AnimInstance)
    {
        FinishEmpoweredHitReaction();
        return;
    }

    //[기존 반응 중단] 이전 종료 신호를 해제하고 패링 반응을 멈춘다.
    if (ParryReactMontage)
    {
        FOnMontageEnded EmptyDelegate;
        AnimInstance->Montage_SetEndDelegate(EmptyDelegate, ParryReactMontage);
        AnimInstance->Montage_Stop(0.1f, ParryReactMontage);
    }

    //[전용 반응 재생] 동작이 없거나 재생에 실패하면 상태를 복구한다.
    if (!EmpoweredHitReactMontage || AnimInstance->Montage_Play(EmpoweredHitReactMontage) <= 0.f)
    {
        FinishEmpoweredHitReaction();
        return;
    }

    //[종료 연결] 실제 몽타주 종료 시 반응 상태를 정리한다.
    FOnMontageEnded EndDelegate;
    EndDelegate.BindUObject(this, &AMordenBossCharacter::OnEmpoweredHitReactMontageEnded);
    AnimInstance->Montage_SetEndDelegate(EndDelegate, EmpoweredHitReactMontage);
}

void AMordenBossCharacter::OnEmpoweredHitReactMontageEnded(UAnimMontage* Montage, bool bInterrupted)
{
    //[종료 대상 확인] 강화 피격 몽타주의 종료 신호만 처리한다.
    if (Montage != EmpoweredHitReactMontage)
    {
        return;
    }

    //[반응 종료] 정상 종료·중단 모두 반응 상태를 정리한다.
    FinishEmpoweredHitReaction();
}

void AMordenBossCharacter::FinishParryReaction()
{
    //[히트스톱 정리] 반응 종료나 사망 시 애니메이션 정지가 남지 않게 한다.
    FinishParryHitStop();

    //[강화 기회 회수] 이번 보스 반응에서 부여한 기회를 만료시킨다.
    if(ParryingPlayer.IsValid())
    {
        ParryingPlayer->ClearEmpoweredThrustOpportunity(this);
    }

    ParryingPlayer.Reset();

	//[패링 반응 종료] 사망 상태는 유지하고 반응 여부만 정리한다.
	bIsParryReacting = false;
}

void AMordenBossCharacter::OnParryReactMontageEnded(UAnimMontage* Montage, bool bInterrupted)
{
    //[반응 종료 확인] 지정한 패링 반응 몽타주의 종료 신호만 처리한다.
    if (Montage != ParryReactMontage)
    {
        return;
    }

    //[반응 상태 정리] 사망 여부는 유지하고 패링 반응을 종료한다.
    FinishParryReaction();
}

bool AMordenBossCharacter::IsParryReactionActive() const
{
    //[반응 상태 확인] 사망한 보스는 강화 공격 기회의 유효 대상으로 보지 않는다.
    return bIsParryReacting && !bIsDead;
}

void AMordenBossCharacter::UpdateApproach(float DeltaTime)
{
    //[접근 차단] 사망·공격·패링 반응 중이거나 대상이 없으면 이동을 멈춘다.
    if (bIsDead || bIsAttacking || bIsParryReacting || bIsEmpoweredHitReacting
        || !TargetPlayer.IsValid()
        || TargetPlayer->GetCurrentActionState() == EMordenActionState::Dead)
    {
        GetCharacterMovement()->StopMovementImmediately();
        ConsumeMovementInputVector();
        return;
    }

    //[돌진 이동 분리] 돌진 중 이동은 돌진 함수에서 처리한다.
    if (CurrentDashState != EMordenDashState::None)
    {
        return;
    }

    //[접근 방향 계산] 높이 차이를 제외하고 플레이어를 향하는 방향을 구한다.
    FVector ToPlayer = TargetPlayer->GetActorLocation() - GetActorLocation();
    ToPlayer.Z = 0.f;

    //[접근 방향 계산] 플레이어를 향하는 수평 방향을 구한다.
    const FVector ApproachDirection = ToPlayer.GetSafeNormal();

    //[회전 속도 제한] 플레이어 방향으로 초당 설정한 각도만큼 회전한다.
    const FRotator TargetRotation = ApproachDirection.Rotation();
    const FRotator NewRotation = FMath::RInterpConstantTo(GetActorRotation(), TargetRotation, DeltaTime, FMath::Max(TurnSpeed, 0.f));

    SetActorRotation(NewRotation);

    //[평타 후퇴] 플레이어를 바라보며 이동 컴포넌트의 벽 충돌과 바닥 처리를 사용한다.
    if (RetreatRemaining > 0.f)
    {
        AddMovementInput(-ApproachDirection, 1.f);
        return;
    }

    //[접근 종료] 지정한 거리 안에서는 이동을 멈춘다.
    if (ToPlayer.SizeSquared() <= FMath::Square(ApproachStopDistance))
    {
        GetCharacterMovement()->StopMovementImmediately();
        ConsumeMovementInputVector();
        return;
    }

    //[보스 접근] 플레이어를 향해 이동 입력을 전달한다.
    AddMovementInput(ApproachDirection, 1.f);
}

void AMordenBossCharacter::UpdateAutoAttack(float DeltaTime)
{
    //[자동 공격 차단] 사망·공격·패링 반응 중이거나 대상이 없으면 처리하지 않는다.
    if (bIsDead || bIsAttacking || bIsParryReacting || bIsEmpoweredHitReacting
        || CurrentDashState != EMordenDashState::None
        || !TargetPlayer.IsValid()
        || TargetPlayer->GetCurrentActionState() == EMordenActionState::Dead)
    {
        RetreatRemaining = 0.f;
        return;
    }

    //[대기 시간 갱신] 행동 가능한 동안 남은 대기 시간을 줄인다.
    AttackWaitRemaining = FMath::Max(0.f, AttackWaitRemaining - DeltaTime);

    //[공격 대기] 대기 시간이 남아 있으면 새 공격을 시작하지 않는다.
    if (AttackWaitRemaining > 0.f)
    {
        return;
    }

    //[돌진 우선 선택] 행동 후 대기가 끝나면 평타보다 돌진을 먼저 확인한다.
    if (RetreatRemaining <= 0.f) { UpdateAutoDash(); }

    //[평타 중복 방지] 돌진 예고가 시작됐다면 평타는 시작하지 않는다.
    if (CurrentDashState != EMordenDashState::None)
    {
        return;
    }

    //[공격 거리 계산] 높이 차이를 제외한 플레이어와의 거리를 구한다.
    FVector ToPlayer = TargetPlayer->GetActorLocation() - GetActorLocation();
    ToPlayer.Z = 0.f;

    //[공격 거리 검사] 평타 거리 밖이면 접근을 계속한다.
    if (ToPlayer.SizeSquared() > FMath::Square(AttackStartDistance))
    {
        RetreatRemaining = 0.f;
        return;
    }

    //[공격 시작 각도] 플레이어가 정면 범위 밖이면 회전을 더 기다린다.
    if (!ToPlayer.IsNearlyZero())
    {
        const FVector PlayerDirection = ToPlayer.GetSafeNormal();
        const FVector ForwardDirection = GetActorForwardVector().GetSafeNormal2D();

        const float DirectionDot = FMath::Clamp(FVector::DotProduct(ForwardDirection, PlayerDirection), -1.f, 1.f);

        const float AngleToPlayer = FMath::RadiansToDegrees(FMath::Acos(DirectionDot));

        if (AngleToPlayer > FMath::Clamp(AttackStartAngle, 0.f, 180.f))
        {
            RetreatRemaining = 0.f;
            return;
        }
    }

    //[후퇴 종료] 2m를 확보하면 공격한다. 벽이나 추격으로 막혀도 한 번만 후퇴한다.
    if (RetreatRemaining > 0.f)
    {
        RetreatRemaining = FMath::Max(0.f, RetreatRemaining - DeltaTime);
        if (RetreatRemaining > 0.f && ToPlayer.SizeSquared() < FMath::Square(200.f)) { return; }

        RetreatRemaining = 0.f;
        GetCharacterMovement()->StopMovementImmediately();
        ConsumeMovementInputVector();
        PlayBasicAttack();
        return;
    }

    //[평타 시작] 기존 공격 함수로 몽타주를 재생한다.
    StartAttack();
}

void AMordenBossCharacter::UpdateAutoDash()
{
    //[전투 단계 확인] 일반 전투에서만 자동 돌진을 선택한다.
    AProject_MordenGameMode* GameMode = Cast<AProject_MordenGameMode>(UGameplayStatics::GetGameMode(this));

    if (!IsValid(GameMode) || GameMode->GetCurrentPhase() != EMordenGamePhase::Combat)
    {
        return;
    }

    //[자동 돌진 조건] 기존 행동과 행동 후 대기가 끝나야 시작한다.
    if (bIsDead || bIsAttacking || bIsParryReacting || bIsEmpoweredHitReacting
        || CurrentDashState != EMordenDashState::None || AttackWaitRemaining > 0.f)
    {
        return;
    }

    //[대상 확인] 대상이 없거나 사망했다면 돌진하지 않는다.
    if (!TargetPlayer.IsValid() || TargetPlayer->GetCurrentActionState() == EMordenActionState::Dead)
    {
        return;
    }

    //[돌진 선택] 쿨타임은 StartDash에서 확인한다.
    StartDash();
}

void AMordenBossCharacter::StartDash()
{
    //[돌진 단계 제한] 일반 전투 단계에서만 돌진을 시작한다.
    AProject_MordenGameMode* GameMode = Cast<AProject_MordenGameMode>(UGameplayStatics::GetGameMode(this));

    if (!IsValid(GameMode) || GameMode->GetCurrentPhase() != EMordenGamePhase::Combat)
    {
        return;
    }

    //[돌진 시작 차단] 사망·공격·패링 반응·돌진 진행 중에는 시작하지 않는다.
    if (bIsDead || bIsAttacking || bIsParryReacting || bIsEmpoweredHitReacting
        || CurrentDashState != EMordenDashState::None || !TargetPlayer.IsValid())
    {
        return;
    }

    //[대상 생존 확인] 사망한 플레이어에게는 돌진하지 않는다.
    if (TargetPlayer->GetCurrentActionState() == EMordenActionState::Dead)
    {
        return;
    }

    //[돌진 쿨타임 확인] 재사용 가능 시각 전에는 새 돌진을 막는다.
    if (GetWorld()->GetTimeSeconds() < NextDashAvailableTime)
    {
        return;
    }

    //[예고 시작] 이동을 멈추고 돌진 예고 단계로 전환한다.
    GetCharacterMovement()->StopMovementImmediately();
    ConsumeMovementInputVector();

    //[기존 속도 보관] 돌진 종료·중단 후 돌아갈 보행 속도를 저장한다.
    SavedWalkSpeedBeforeDash = GetCharacterMovement()->MaxWalkSpeed;

    RetreatRemaining = 0.f;
    CurrentDashState = EMordenDashState::Telegraph;
    StopDashEffects();
        if (auto* Motion = Cast<UMordenMotion>(GetMesh()->GetAnimInstance()))
        {
            Motion->ResetWindow();
            Motion->Play(TEXT("Tell"));
        }

    //[예고 시간 시작] 설정한 예고 시간부터 단계 시간을 계산한다.
    DashStateTimeRemaining = FMath::Max(DashTelegraphDuration, 0.01f);
}

//[돌진 거리표] 전달본 02 부록 표 3의 일격 시각과 누적 거리(cm)를 사용한다.
void AMordenBossCharacter::ApplyDashStep(float DeltaTime)
{
    if (DeltaTime <= 0.f)
    {
        return;
    }

    static constexpr float Times[] = {0.f, .017f, .033f, .050f, .433f, .483f, .533f, .600f, .667f, .750f, .883f};
    static constexpr float Distances[] = {0.f, 26.f, 48.f, 67.5f, 486.1f, 520.3f, 537.5f, 553.2f, 562.2f, 566.4f, 566.7f};
    static_assert(UE_ARRAY_COUNT(Times) == UE_ARRAY_COUNT(Distances));
    const float Duration = FMath::Max(DashDuration, 0.01f);
    const float RunDistance = DashDistance - Distances[UE_ARRAY_COUNT(Distances) - 1];
    const auto DistanceAt = [this, Duration, RunDistance](float Elapsed)
    {
        const float Time = FMath::Clamp(Elapsed / Duration, 0.f, 1.f) * 1.283f;
        if (Time <= 0.4f)
        {
            //[달리기] 기본 353.3cm를 이동하며 마지막 속도가 1000cm/s가 되도록 등가속한다.
            const float Alpha = Time / 0.4f;
            const float EndSlope = FMath::Min(DashSpeed * Duration * (0.4f / 1.283f), 2.f * RunDistance);
            return Alpha * (RunDistance + (EndSlope - RunDistance) * (Alpha - 1.f));
        }
        const float StrikeTime = Time - 0.4f;
        for (int32 Index = 1; Index < UE_ARRAY_COUNT(Times); ++Index)
        {
            if (StrikeTime <= Times[Index])
            {
                const float Alpha = (StrikeTime - Times[Index - 1]) / (Times[Index] - Times[Index - 1]);
                return RunDistance + FMath::Lerp(Distances[Index - 1], Distances[Index], Alpha);
            }
        }
        return DashDistance;
    };

    //[프레임 이동] 벽에 막혀 이동하지 못한 거리를 이후 프레임에 더하지 않는다.
    const float Elapsed = Duration - DashStateTimeRemaining;
    const float Speed = FMath::Max(0.f, DistanceAt(Elapsed + DeltaTime) - DistanceAt(Elapsed)) / DeltaTime;
    UCharacterMovementComponent* Movement = GetCharacterMovement();
    Movement->MaxWalkSpeed = Speed;
    Movement->Velocity.X = DashDirection.X * Speed;
    Movement->Velocity.Y = DashDirection.Y * Speed;
    AddMovementInput(DashDirection, 1.f);
    DashStateTimeRemaining = FMath::Max(0.f, DashStateTimeRemaining - DeltaTime);
}

void AMordenBossCharacter::UpdateDash(float DeltaTime)
{
    //[돌진 미진행] 돌진 중이 아니면 처리하지 않는다.
    if (CurrentDashState == EMordenDashState::None)
    {
        return;
    }

    //[돌진 중단] 보스가 대상이 사망했거나 대상이 사라지면 돌진을 정리한다.
    if (bIsDead || !TargetPlayer.IsValid() || TargetPlayer->GetCurrentActionState() == EMordenActionState::Dead)
    {
        FinishDash();
        return;
    }

    //[돌진 예고 추적] 제자리에서 플레이어를 향해 제한된 속도로 회전한다.
    if (CurrentDashState == EMordenDashState::Telegraph)
    {
        if (!bTelegraphEffectStarted && DashStateTimeRemaining <= 0.6f) { StartDashTelegraphEffect(); }
        GetCharacterMovement()->StopMovementImmediately();
        ConsumeMovementInputVector();

        FVector ToPlayer = TargetPlayer->GetActorLocation() - GetActorLocation();
        ToPlayer.Z = 0.f;

        if (!ToPlayer.IsNearlyZero())
        {
            SetActorRotation(FMath::RInterpConstantTo(GetActorRotation(), ToPlayer.Rotation(), DeltaTime, FMath::Max(TurnSpeed, 0.f)));
        }
    }

    //[돌진 이동 유지] 시작할 때 저장한 방향으로만 이동한다.
    if (CurrentDashState == EMordenDashState::Dashing)
    {
        UpdateDashTrace();
        if (DashStateTimeRemaining > 0.f)
        {
            ApplyDashStep(DeltaTime);
            return;
        }
    }

    //[단계 시간 갱신] 현재 단계의 남은 시간을 줄인다.
    DashStateTimeRemaining = FMath::Max(0.f, DashStateTimeRemaining - DeltaTime);

    if (DashStateTimeRemaining > 0.f)
    {
        return;
    }

    //[예고 종료] 예고 시간이 지나면 돌진 직전 대기로 전환한다.
    if (CurrentDashState == EMordenDashState::Telegraph)
    {
        //[돌진 방향 확정] 예고가 끝난 순간 보스가 바라보는 방향을 저장한다.
        DashDirection = GetActorForwardVector().GetSafeNormal2D();

        CurrentDashState = EMordenDashState::Waiting;
        DashStateTimeRemaining = FMath::Max(DashWaitDuration, 0.01f);
        return;
    }

    //[돌진 시작] 대기가 끝나면 미리 확정한 방향으로 돌진한다.
    if (CurrentDashState == EMordenDashState::Waiting)
    {
        //[돌진 판정 준비] 이전 타격 기록을 비우고 검사 시작 위치를 저장한다.
        HitActorsThisAttack.Reset();
        PreviousDashTraceLocation = GetActorLocation();

        CurrentDashState = EMordenDashState::Dashing;
        MordenCombatEffects::Stop(DashTelegraphEffect);
        if (Cast<UMordenMotion>(GetMesh()->GetAnimInstance()))
        {
            DashTrailEffect = MordenCombatEffects::Attached(TEXT("Combat/Boss/NS_Boss_DashTrail_v05"), GetMesh());
        }
        if (auto* Motion = Cast<UMordenMotion>(GetMesh()->GetAnimInstance()))
        {
            Motion->ResetWindow();
            Motion->FastCloth(true);
            Motion->Play(TEXT("Run"));
        }
        DashStateTimeRemaining = FMath::Max(DashDuration, 0.01f);
        ApplyDashStep(DeltaTime);
        return;
    }

    //[돌진 종료] 이동을 멈추고 기존 속도로 복원한 뒤 회수를 시작한다.
    if (CurrentDashState == EMordenDashState::Dashing)
    {
        GetCharacterMovement()->StopMovementImmediately();
        ConsumeMovementInputVector();
        GetCharacterMovement()->MaxWalkSpeed = SavedWalkSpeedBeforeDash;

        CurrentDashState = EMordenDashState::Recovery;
        MordenCombatEffects::Stop(DashTrailEffect, false);
        if (auto* Motion = Cast<UMordenMotion>(GetMesh()->GetAnimInstance()))
        {
            Motion->ResetWindow();
            Motion->FastCloth(false);
            Motion->Play(TEXT("Recover"), 1.966667f / DashRecoveryDuration);
        }
        DashStateTimeRemaining = FMath::Max(DashRecoveryDuration, 0.01f);
        return;
    }

    //[회수 종료] 회수가 끝난 시점부터 돌진 쿨타임을 계산한다.
    if (CurrentDashState == EMordenDashState::Recovery)
    {
        NextDashAvailableTime = GetWorld()->GetTimeSeconds() + FMath::Max(DashCooldown, 0.f);

        FinishDash();
    }
}

void AMordenBossCharacter::FinishDash()
{
    StopDashEffects();
    //[중복 정리 방지] 돌진 중이 아니면 기존 속도를 변경하지 않는다.
    if (CurrentDashState == EMordenDashState::None)
    {
        return;
    }

    if (CurrentDashState == EMordenDashState::Dashing)
    {
        if (auto* Motion = Cast<UMordenMotion>(GetMesh()->GetAnimInstance()))
        {
            Motion->FastCloth(false);
            //[돌진 중단] 회수로 넘어가지 않는 경우에만 일격의 마지막 자세를 해제한다.
            Motion->Montage_Stop(0.1f, Motion->Clip(TEXT("Strike")));
        }
    }

    //[돌진 이동 종료] 이동 속도와 남아 있는 입력을 정리한다.
    GetCharacterMovement()->StopMovementImmediately();
    ConsumeMovementInputVector();
    GetCharacterMovement()->MaxWalkSpeed = SavedWalkSpeedBeforeDash;

    //[돌진 상태 초기화] 단계와 시간·방향을 기본 값으로 돌린다.
    CurrentDashState = EMordenDashState::None;
    DashStateTimeRemaining = 0.f;
    DashDirection = FVector::ZeroVector;

    //[다음 공격 대기] 회수가 끝난 뒤에도 다음 공격까지 대기한다.
    AttackWaitRemaining = FMath::Max(AttackWaitDuration, 0.01f);
}

void AMordenBossCharacter::UpdateDashTrace()
{
    //[돌진 판정 조건] 살아 있는 보스가 실제 돌진 중일 때만 검사한다.
    if (bIsDead || CurrentDashState != EMordenDashState::Dashing)
    {
        return;
    }

    //[검사 구간] 이전 위치부터 현재 위치까지의 이동 경로를 사용한다.
    FVector TraceStart = PreviousDashTraceLocation;
    FVector TraceEnd = GetActorLocation();
    float Radius = DashTraceRadius;
    if (auto* Motion = Cast<UMordenMotion>(GetMesh()->GetAnimInstance()))
    {
        if (DashDuration - DashStateTimeRemaining >= 0.4f && Motion->Montage_IsPlaying(Motion->Clip(TEXT("Run"))))
        {
            MordenCombatEffects::Stop(DashTrailEffect, false);
            Motion->Play(TEXT("Strike"));
        }
        if (!Motion->InWindow(Motion->Clip(TEXT("Strike")), 0.37f, 0.55f)
            || !IsValid(SwordTraceStartComponent) || !IsValid(SwordTraceEndComponent)) { return; }
        TraceStart = SwordTraceStartComponent->GetComponentLocation();
        TraceEnd = SwordTraceEndComponent->GetComponentLocation();
        Radius = 5.f;
    }
    PreviousDashTraceLocation = TraceEnd;

    //[검사 대상 종료] 캐릭터 등 Pawn 객체를 검사한다.
    TArray<TEnumAsByte<EObjectTypeQuery>> ObjectTypes;
    ObjectTypes.Add(UEngineTypes::ConvertToObjectType(ECC_Pawn));

    //[자신 제외] 보스 자신은 돌진 검사 대상에서 제외한다.
    TArray<AActor*> ActorsToIgnore;
    ActorsToIgnore.Add(this);

    //[검사 결과] 이동 경로에서 감지한 충돌 정보를 저장한다.
    TArray<FHitResult> HitResults;

    //[돌진 경로 검사] 이전 위치부터 현재 위치까지 구를 이동시키며 검사한다.
    auto Trace = [&](FVector A, FVector B)
    {
        return UKismetSystemLibrary::SphereTraceMultiForObjects(this, A, B, FMath::Max(Radius, 1.f),
            ObjectTypes, false, ActorsToIgnore, EDrawDebugTrace::None, HitResults, true);
    };
    if (auto* Motion = Cast<UMordenMotion>(GetMesh()->GetAnimInstance()))
    {
        Motion->SampleBlade(TraceStart, TraceEnd, Trace);
    }
    else { Trace(TraceStart, TraceEnd); }

    //[돌진 피해 전달] 감지한 플레이어에게 돌진당 한 번만 피해를 준다.
    for (const FHitResult& Hit : HitResults)
    {
        AProject_MordenCharacter* Player = Cast<AProject_MordenCharacter>(Hit.GetActor());

        if (!IsValid(Player) || Player->GetCurrentActionState() == EMordenActionState::Dead)
        {
            continue;
        }

        const TWeakObjectPtr<AActor> HitActorKey(Player);
        if (HitActorsThisAttack.Contains(HitActorKey))
        {
            continue;
        }

        HitActorsThisAttack.Add(HitActorKey);

        //[패링 불가] 평타의 패링 검사를 거치지 않고 피해를 전달한다.
        if (UGameplayStatics::ApplyDamage(Player, DashDamage, GetController(), this, UDamageType::StaticClass()) > 0.f
            && Cast<UMordenMotion>(GetMesh()->GetAnimInstance()))
        {
            MordenAudio::At(this, TEXT("SW_E9_ParkHit_S260"), Hit.ImpactPoint);
        }
    }
}