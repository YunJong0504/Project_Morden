// Fill out your copyright notice in the Description page of Project Settings.


#include "MordenTutorialRockfall.h"
#include "Components/SphereComponent.h"
#include "Project_MordenCharacter.h"
#include "Kismet/KismetSystemLibrary.h"
#include "DrawDebugHelpers.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "NiagaraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/AudioComponent.h"
#include "Sound/AmbientSound.h"
#include "Sound/SoundBase.h"
#include "EngineUtils.h"

// Sets default values
AMordenTutorialRockfall::AMordenTutorialRockfall()
{
	//[낙석 갱신] 실제 돌이 발동한 동안에만 위치를 갱신한다.
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	//[낙석 발동 범위] 반경 5m의 구체를 만들고 액터의 루트로 지정한다.
	TriggerSphere = CreateDefaultSubobject<USphereComponent>(TEXT("TriggerSphere"));
	SetRootComponent(TriggerSphere);
	TriggerSphere->InitSphereRadius(500.f);

	//[낙석 감지 설정] 통행을 막지 않고 Pawn 채널의 겹침만 감지한다.
	TriggerSphere->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	TriggerSphere->SetCollisionResponseToAllChannels(ECR_Ignore);
	TriggerSphere->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	TriggerSphere->SetGenerateOverlapEvents(true);
}

// Called when the game starts or when spawned
void AMordenTutorialRockfall::BeginPlay()
{
	Super::BeginPlay();
	
	ImpactPoint = GetActorLocation();
	if (ActorHasTag(TEXT("MordenBoulder"))) { BindBoulder(); }

	//[낙석 겹침 연결] 감지 구체가 액터에 들어오면 발동 조건을 검사한다.
	TriggerSphere->OnComponentBeginOverlap.AddDynamic(this, &AMordenTutorialRockfall::OnTriggerBeginOverlap);
}

void AMordenTutorialRockfall::BindBoulder()
{
	//[돌 연결] 레벨이 달라도 수평 위치가 일치하는 원본 돌만 찾는다.
	UClass* Class = LoadClass<AActor>(nullptr, TEXT("/Game/YOONG/Tutorial/Boulder_v01/BP_Tut_FallingBoulder.BP_Tut_FallingBoulder_C"));
	if (!Class) { return; }
	for (TActorIterator<AActor> It(GetWorld(), Class); It; ++It)
	{
		if (FVector::Dist2D(It->GetActorLocation(), GetActorLocation()) > 30.f) { continue; }
		auto* Mesh = It->FindComponentByClass<UStaticMeshComponent>();
		if (!Mesh || !Mesh->GetStaticMesh()) { continue; }
		Boulder = Mesh;
		DropStart = Mesh->GetComponentLocation();
		//[판정 분리] 이동 중 밀어내지 않고 착지 순간에만 피격을 검사한다.
		Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		FCollisionQueryParams Params(SCENE_QUERY_STAT(RockfallFloor), false, *It);
		Params.AddIgnoredActor(this);
		FHitResult Ground;
		//[경사로] 캐릭터를 막는 바닥의 법선과 돌 반경으로 접촉 위치를 맞춘다.
		if (GetWorld()->LineTraceSingleByChannel(Ground, DropStart, DropStart - FVector::UpVector * 650.f, ECC_Pawn, Params)
			&& Ground.ImpactNormal.Z > 0.5f && !Cast<APawn>(Ground.GetActor()))
		{
			ImpactPoint = Ground.ImpactPoint;
		}
		const float Radius = Mesh->Bounds.BoxExtent.Z;
		const float Lift = Radius / FMath::Max(Ground.ImpactNormal.Z, 0.8f);
		DropEnd = ImpactPoint + FVector::UpVector * Lift + (DropStart - Mesh->Bounds.Origin);
		FallSeconds = FMath::Min(WarningDuration, FMath::Sqrt(2.f * FMath::Max(1.f, float(DropStart.Z - DropEnd.Z)) / 980.f));
		break;
	}
	if (!Boulder.IsValid())
	{
		UE_LOG(LogTemp, Warning, TEXT("낙석 메시 연결 실패 %s"), *GetName());
		return;
	}
	for (TActorIterator<AAmbientSound> It(GetWorld()); It; ++It)
	{
		if (FVector::Dist2D(It->GetActorLocation(), DropStart) > 30.f) { continue; }
		auto* Audio = It->GetAudioComponent();
		if (!Audio || !Audio->Sound) { continue; }
		const FString Name = Audio->Sound->GetName();
		if (Name.Contains(TEXT("RockWarn"))) { WarningSound = Audio; }
		if (Name.Contains(TEXT("RockImpact"))) { ImpactSound = Audio; }
	}
}

void AMordenTutorialRockfall::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	Elapsed += DeltaTime;
	const float Remaining = WarningDuration - Elapsed;
	if (Remaining > FallSeconds) { return; }
	if (WarningFX.IsValid())
	{
		WarningFX->DeactivateImmediate();
		WarningFX.Reset();
	}
	if (Boulder.IsValid())
	{
		const float Alpha = FMath::Clamp(1.f - Remaining / FallSeconds, 0.f, 1.f);
		Boulder->SetWorldLocation(FMath::Lerp(DropStart, DropEnd, Alpha * Alpha));
	}
	if (Remaining <= 0.f)
	{
		SetActorTickEnabled(false);
		HandleRockfallImpact();
	}
}

void AMordenTutorialRockfall::OnTriggerBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex,
	bool bFromSweep, const FHitResult& SweepResult)
{
	//[낙석 발동 조건] 플레이어가 처음 들어왔을 때만 발동한다.
	const AProject_MordenCharacter* Player = Cast<AProject_MordenCharacter>(OtherActor);
	if (bHasTriggered || !IsValid(Player) || !Player->IsPlayerControlled())
	{
		return;
	}

	//[낙석 발동 기록] 다시 들어와도 발동하지 않도록 기록한다.
	bHasTriggered = true;

	//[낙석 예고 표시] 착지 판정 범위를 예고 시간 동안 노란색으로 표시한다.
	if (ActorHasTag(TEXT("MordenBoulder")))
	{
		auto* FX = LoadObject<UNiagaraSystem>(nullptr, TEXT("/Game/YOONG/VFX/Env/Rockfall/NS_Env_Rockfall_Warn_v06.NS_Env_Rockfall_Warn_v06"));
		if (FX) { WarningFX = UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, FX, ImpactPoint); }
		if (WarningSound.IsValid()) { WarningSound->Play(); }
		if (Boulder.IsValid())
		{
			SetActorTickEnabled(true);
			return;
		}
	}
	else DrawDebugSphere(GetWorld(), GetActorLocation(), ImpactRadius, 24, FColor::Yellow, false, FMath::Max(WarningDuration, 0.01f));

	//[낙석 착지 예약] 예고 시간이 지나면 착지 처리를 한 번 실행한다.
	GetWorldTimerManager().SetTimer(
		ImpactTimerHandle,
		this,
		&AMordenTutorialRockfall::HandleRockfallImpact,
		FMath::Max(WarningDuration, 0.01f),
		false);
}

void AMordenTutorialRockfall::HandleRockfallImpact()
{
	//[낙석 착지 표시] 실제로 검사하는 범위를 빨간색으로 표시한다.
	if (ActorHasTag(TEXT("MordenBoulder")))
	{
		auto* FX = LoadObject<UNiagaraSystem>(nullptr, TEXT("/Game/YOONG/VFX/Env/Rockfall/NS_Env_Rockfall_Impact_v07.NS_Env_Rockfall_Impact_v07"));
		if (FX) { UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, FX, ImpactPoint); }
		if (ImpactSound.IsValid()) { ImpactSound->Play(); }
		if (Boulder.IsValid())
		{
			Boulder->GetOwner()->Destroy();
			Boulder.Reset();
		}
	}
	else DrawDebugSphere(GetWorld(), GetActorLocation(), ImpactRadius, 24, FColor::Red, false, 0.5f);

	//[낙석 착지 범위] 착지 지점 주변에서 플레이어 캐릭터 후보를 찾는다.
	const TArray<TEnumAsByte<EObjectTypeQuery>> ObjectTypes = {UEngineTypes::ConvertToObjectType(ECC_Pawn)};
	TArray<AActor*> OverlappingActors;
	UKismetSystemLibrary::SphereOverlapActors(this, ImpactPoint, ImpactRadius, ObjectTypes, AProject_MordenCharacter::StaticClass(), {}, OverlappingActors);

	//[낙석 피격 적용] 착지 순간 범위 안에 있는 플레이어에게 피격 반응을 요청한다.
	for (AActor* Actor : OverlappingActors)
	{
		AProject_MordenCharacter* Player = Cast<AProject_MordenCharacter>(Actor);
		if (IsValid(Player) && Player->IsPlayerControlled())
		{
			Player->ReactToTutorialRockfall();
		}
	}
}