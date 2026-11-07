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

	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

};
