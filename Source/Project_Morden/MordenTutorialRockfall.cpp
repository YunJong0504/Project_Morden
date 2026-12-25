// Fill out your copyright notice in the Description page of Project Settings.


#include "MordenTutorialRockfall.h"
#include "Components/SphereComponent.h"
#include "Project_MordenCharacter.h"
#include "Kismet/KismetSystemLibrary.h"
#include "DrawDebugHelpers.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"

// Sets default values
AMordenTutorialRockfall::AMordenTutorialRockfall()
{
	//[낙석 갱신] 예고와 착지 시점은 타이머로 처리하므로 Tick을 끈다.
	PrimaryActorTick.bCanEverTick = false;

	//[낙석 발동 범위] 반경 6m의 구체를 만들고 액터의 루트로 지정한다.
	TriggerSphere = CreateDefaultSubobject<USphereComponent>(TEXT("TriggerSphere"));
	SetRootComponent(TriggerSphere);
	TriggerSphere->InitSphereRadius(600.f);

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
	
	//[낙석 겹침 연결] 감지 구체가 액터에 들어오면 발동 조건을 검사한다.
	TriggerSphere->OnComponentBeginOverlap.AddDynamic(this, &AMordenTutorialRockfall::OnTriggerBeginOverlap);
}

// Called every frame
void AMordenTutorialRockfall::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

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
		if (FX) { UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, FX, GetActorLocation()); }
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
		if (FX) { UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, FX, GetActorLocation()); }
	}
	else DrawDebugSphere(GetWorld(), GetActorLocation(), ImpactRadius, 24, FColor::Red, false, 0.5f);

	//[낙석 착지 범위] 착지 지점 주변에서 플레이어 캐릭터 후보를 찾는다.
	const TArray<TEnumAsByte<EObjectTypeQuery>> ObjectTypes = {UEngineTypes::ConvertToObjectType(ECC_Pawn)};
	TArray<AActor*> OverlappingActors;
	UKismetSystemLibrary::SphereOverlapActors(this, GetActorLocation(), ImpactRadius, ObjectTypes, AProject_MordenCharacter::StaticClass(), {}, OverlappingActors);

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