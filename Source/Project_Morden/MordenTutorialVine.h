// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MordenTutorialVine.generated.h"

class UStaticMeshComponent;

UCLASS()
class PROJECT_MORDEN_API AMordenTutorialVine : public AActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	AMordenTutorialVine();

	//[넝쿨 피격] 피해를 받아 남은 적중 횟수를 줄인다.
	virtual float TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;

protected:
	//[넝쿨 메시] 넝쿨의 외형을 표시하고 검 판정을 받는다.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Tutorial")
	UStaticMeshComponent* VineMesh;

	//[넝쿨 적중 횟수] 일반 공격이 적중할 때 마다 1씩 줄어든다.
	int32 RemainingHits = 2;
	TWeakObjectPtr<class USkeletalMeshComponent> GateVisual;

	//[넝쿨 쓰러짐 시간] 잘린 뒤 바닥 방향으로 기울어지는 데 걸리는 시간이다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Tutorial", meta=(ClampMin="0.01"))
	float FallDuration = 0.7f;

	//[넝쿨 쓰러짐 진행] 쓰러지기 시작한 뒤 흐른 시간이다.
	float FallElapsedTime = 0.f;

	//[넝쿨 시작 회전] 쓰러지기 직전의 회전을 보관한다.
	FQuat FallStartRotation = FQuat::Identity;

	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

};
