// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TimerManager.h"
#include "MordenTutorialRockfall.generated.h"

class USphereComponent;
class USkeletalMeshComponent;
class UAnimSequence;
class UMaterialInstanceDynamic;
class UNiagaraSystem;
class USoundBase;

UENUM(BlueprintType)
enum class EMordenRockfallStage : uint8
{
	Waiting,
	Falling,
	Rolling,
	Breaking,
	Finished
};

UCLASS()
class PROJECT_MORDEN_API AMordenTutorialRockfall : public AActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	AMordenTutorialRockfall();

protected:
	//[낙석 발동 범위] 플레이어가 들어오면 낙석 예고를 시작한다.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Tutorial|Rockfall")
	USphereComponent* TriggerSphere;

	//[최종 낙석 연출] 낙하와 굴러가며 파괴되는 동작을 원본 스켈레탈 메시로 재생한다.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Tutorial|Rockfall")
	TObjectPtr<USkeletalMeshComponent> RockVisual;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Tutorial|Rockfall")
	EMordenRockfallStage RockStage = EMordenRockfallStage::Waiting;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Tutorial|Rockfall")
	int32 DeliveredRockIndex = 0;

	//[낙석 발동 감지] 플레이어가 범위에 들어오면 예고를 시작한다.
	UFUNCTION()
	void OnTriggerBeginOverlap(UPrimitiveComponent* OverlappedComponent,
		AActor* OtherActor, UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	//[낙석 중복 방지] 한 번 발동하면 다시 범위에 들어와도 재발동하지 않는다.
	bool bHasTriggered = false;

	//[낙석 예고 시간] 발동부터 착지까지 기다리는 시간이다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Tutorial|Rockfall", meta = (ClampMin = "0.01"))
	float WarningDuration = 1.5f;

	//[낙석 착지 반경] 착지 순간 플레이어 피격을 검사할 범위다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Tutorial|Rockfall", meta = (ClampMin = "1.0"))
	float ImpactRadius = 150.f;

	//[배치 낙석] 맵에 있는 돌과 같은 지점의 음향을 연결한다.
	void BindBoulder();
	bool BindDeliveredRock();
	void TickDeliveredRock(float DeltaTime);
	void UpdateHopEffect();
	void BreakDeliveredRock();
	void FinishDeliveredRock();

	UPROPERTY(Transient)
	TObjectPtr<UAnimSequence> RockAnimation;
	UPROPERTY(Transient)
	TObjectPtr<UNiagaraSystem> LandEffect;
	UPROPERTY(Transient)
	TObjectPtr<UNiagaraSystem> HopEffect;
	UPROPERTY(Transient)
	TObjectPtr<UNiagaraSystem> BreakEffect;
	UPROPERTY(Transient)
	TObjectPtr<USoundBase> FallSound;
	UPROPERTY(Transient)
	TObjectPtr<USoundBase> RollSound;
	UPROPERTY(Transient)
	TObjectPtr<USoundBase> BreakSound;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInstanceDynamic>> RockMaterials;
	TWeakObjectPtr<class UAudioComponent> RollingAudio;
	FVector BreakPoint = FVector::ZeroVector;
	float BreakTime = 0.f;
	bool bWasGrounded = true;
	TWeakObjectPtr<class UStaticMeshComponent> Boulder;
	TWeakObjectPtr<class UAudioComponent> WarningSound;
	TWeakObjectPtr<class UAudioComponent> ImpactSound;
	TWeakObjectPtr<class UNiagaraComponent> WarningFX;
	FVector DropStart = FVector::ZeroVector;
	FVector DropEnd = FVector::ZeroVector;
	FVector ImpactPoint = FVector::ZeroVector;
	float Elapsed = 0.f;
	float FallSeconds = 0.f;

	//[낙석 착지 타이머] 예고가 끝나는 시점에 착지 처리를 예약한다.
	FTimerHandle ImpactTimerHandle;

	//[낙석 착지 처리] 착지 범위 안의 플레이어에게 피격 반응을 적용한다.
	void HandleRockfallImpact();

	// Called when the game starts or when spawned
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

};
