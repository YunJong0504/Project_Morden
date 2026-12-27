#include "MordenArenaEntrance.h"
#include "Components/BoxComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Project_MordenCharacter.h"
#include "Project_MordenGameMode.h"
#include "TimerManager.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerStart.h"
#include "EngineUtils.h"

AMordenArenaEntrance::AMordenArenaEntrance()
{
	//[입구 갱신] 겹침 이벤트로 처리하므로 매 프레임 갱신하지 않는다.
	PrimaryActorTick.bCanEverTick = false;

	//[입구 감지 범위] 전체 크기 2m x 4m x 3m의 상자를 루트로 지정한다.
	TriggerBox = CreateDefaultSubobject<UBoxComponent>(TEXT("TriggerBox"));
	SetRootComponent(TriggerBox);
	TriggerBox->InitBoxExtent(FVector(100.f, 200.f, 150.f));

	//[입구 충돌 설정] 다른 채널은 무시하고 Pawn의 겹침만 감지한다.
	TriggerBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	TriggerBox->SetCollisionResponseToAllChannels(ECR_Ignore);
	TriggerBox->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	TriggerBox->SetGenerateOverlapEvents(true);

	//[입구 차단 범위] 로컬 +X를 입장 방향으로 삼고 감지 범위 뒤에 차단벽을 둔다.
	EntranceBlocker = CreateDefaultSubobject<UBoxComponent>(TEXT("EntranceBlocker"));
	EntranceBlocker->SetupAttachment(TriggerBox);
	EntranceBlocker->InitBoxExtent(FVector(25.f, 200.f, 150.f));
	EntranceBlocker->SetRelativeLocation(FVector(-250.f, 0.f, 0.f));

	//[입구 차단 설정] 처음에는 열어 두며 카메라와 검 판정은 막지 않는다.
	EntranceBlocker->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	EntranceBlocker->SetCollisionResponseToAllChannels(ECR_Ignore);
	EntranceBlocker->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
	EntranceBlocker->SetGenerateOverlapEvents(false);
}

void AMordenArenaEntrance::BeginPlay()
{
	Super::BeginPlay();
	if (ActorHasTag(TEXT("MordenFogGate")))
	{
		auto* Fog = LoadObject<UNiagaraSystem>(nullptr, TEXT("/Game/ProjectMorden/YOONG/VFX/Env/FogGate/NS_Env_FogGate_v07d.NS_Env_FogGate_v07d"));
		if (Fog) { UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, Fog, GetActorLocation() - FVector(0,0,150)); }
	}

	//[입구 겹침 연결] 진입한 대상과 현재 진행 단계를 검사한다.
	TriggerBox->OnComponentBeginOverlap.AddDynamic(this, &AMordenArenaEntrance::OnTriggerBeginOverlap);

	//[입구 초기 확인 예약] 게임모드와 플레이어의 시작 처리가 끝난 뒤 확인한다.
	GetWorldTimerManager().SetTimerForNextTick(this, &AMordenArenaEntrance::InitializeEntrance);
}

void AMordenArenaEntrance::InitializeEntrance()
{
	//[재도전 봉쇄 복원] 첫 패링이나 전투에서 시작하면 입구를 닫아 둔다.
	const AProject_MordenGameMode* GameMode = Cast<AProject_MordenGameMode>(UGameplayStatics::GetGameMode(this));
	if (IsValid(GameMode) && (GameMode->GetCurrentPhase() == EMordenGamePhase::FirstParry
		|| GameMode->GetCurrentPhase() == EMordenGamePhase::Combat))
	{
		CloseEntrance();
		return;
	}

	//[초기 겹침 확인] 시작할 때 이미 감지 범위 안에 있어도 진입을 처리한다.
	TArray<AActor*> OverlappingActors;
	TriggerBox->GetOverlappingActors(OverlappingActors, AProject_MordenCharacter::StaticClass());
	for (AActor* Actor : OverlappingActors)
	{
		TryActivateEntrance(Actor);
	}
}

void AMordenArenaEntrance::RefreshEntranceState()
{
	//[이미 진입한 입구 제외] 화면 전환으로 완료한 입장이 다시 처리되지 않게 한다.
	if (!bHasTriggered)
	{
		InitializeEntrance();
	}
}

void AMordenArenaEntrance::OnTriggerBeginOverlap(UPrimitiveComponent* OverlappedComponent,
	AActor* OtherActor, UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	TryActivateEntrance(OtherActor);
}

void AMordenArenaEntrance::TryActivateEntrance(AActor* OtherActor)
{
	//[입구 발동 조건] 플레이어가 처음 진입했을 때만 처리한다.
	AProject_MordenCharacter* Player = Cast<AProject_MordenCharacter>(OtherActor);
	if (bHasTriggered || !IsValid(Player) || !Player->IsPlayerControlled())
	{
		return;
	}

	//[입구 진행 확인] 튜토리얼 단계에서만 첫 패링을 시작할 수 있다.
	AProject_MordenGameMode* GameMode = Cast<AProject_MordenGameMode>(UGameplayStatics::GetGameMode(this));
	if (!IsValid(GameMode) || GameMode->GetCurrentPhase() != EMordenGamePhase::Tutorial || !GameMode->CanEnterArena())
	{
		return;
	}

	//[남쪽 안개문] 원본의 차단벽은 유지하고 암전 중 지정된 시작점으로 옮긴다.
	if (ActorHasTag(TEXT("MordenFogGate")))
	{
		for (TActorIterator<APlayerStart> It(GetWorld()); It; ++It)
		{
			if (It->PlayerStartTag != TEXT("MordenArenaStart")) { continue; }
			auto* Camera = UGameplayStatics::GetPlayerCameraManager(this, 0);
			if (Camera) { Camera->SetManualCameraFade(1.f, FLinearColor::Black, false); }
			if (!Player->TeleportTo(It->GetActorLocation(), It->GetActorRotation()))
			{
				if (Camera) { Camera->StopCameraFade(); }
				UE_LOG(LogTemp, Warning, TEXT("아레나 시작 위치 충돌"));
				return;
			}
			Player->GetCharacterMovement()->StopMovementImmediately();
			Player->GetController()->SetControlRotation(It->GetActorRotation());
			CloseEntrance();
			GameMode->StartBossIntro();
			if (Camera) { Camera->StartCameraFade(1.f, 0.f, 0.45f, FLinearColor::Black); }
			return;
		}
		return;
	}

	//[입구 봉쇄 처리] 첫 패링 전환 전에 중복 진입과 퇴장을 막는다.
	CloseEntrance();

	//[보스 등장] 연출이 끝나면 첫 패링을 시작한다.
	GameMode->StartBossIntro();
}

void AMordenArenaEntrance::CloseEntrance()
{
	//[입구 발동 기록] 다른 컴포넌트의 겹침이나 재진입으로 다시 전환하지 않는다.
	bHasTriggered = true;
	TriggerBox->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	EntranceBlocker->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
}
