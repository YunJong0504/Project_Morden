#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MordenArenaEntrance.generated.h"

class UBoxComponent;

UCLASS()
class PROJECT_MORDEN_API AMordenArenaEntrance : public AActor
{
	GENERATED_BODY()

public:
	//[입구 기본 설정] 플레이어 진입을 감지할 범위를 준비한다.
	AMordenArenaEntrance();

	//[입구 발동 조회] 입장이 처리되었는지 확인한다.
	UFUNCTION(BlueprintPure, Category = "Tutorial|ArenaEntrance")
	bool HasTriggeredEntrance() const { return bHasTriggered; }

	//[입구 상태 갱신] 시작 화면에서 게임으로 전환한 뒤 초기 겹침을 다시 확인한다.
	void RefreshEntranceState();

protected:
	//[입구 시작] 감지 범위의 겹침 이벤트를 연결한다.
	virtual void BeginPlay() override;

	//[입구 감지 범위] 통행을 막지 않고 플레이어의 진입을 감지한다.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Tutorial|ArenaEntrance")
	UBoxComponent* TriggerBox;

	//[입구 통행 차단] 입장 후 뒤쪽 통로에서 플레이어의 퇴장을 막는다.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Tutorial|ArenaEntrance")
	UBoxComponent* EntranceBlocker;

	//[입구 초기 확인] 초기 진행 상태와 이미 범위에 있는 플레이어를 확인한다.
	void InitializeEntrance();

	//[입구 플레이어 확인] 유효한 진입을 처리하고 첫 패링을 시작한다.
	void TryActivateEntrance(AActor* OtherActor);

	//[입구 봉쇄] 진입 감지를 종료하고 뒤쪽 통행을 막는다.
	void CloseEntrance();

	//[입구 중복 방지] 첫 진입 처리 이후에는 다시 발동하지 않는다.
	bool bHasTriggered = false;

	//[입구 진입 처리] 튜토리얼 중 플레이어가 들어오면 첫 패링 단계로 전환한다.
	UFUNCTION()
	void OnTriggerBeginOverlap(UPrimitiveComponent* OverlappedComponent,
		AActor* OtherActor, UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);
};
