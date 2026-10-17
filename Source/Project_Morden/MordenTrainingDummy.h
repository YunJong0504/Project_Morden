// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MordenTrainingDummy.generated.h"

class UStaticMeshComponent;

UCLASS()
class PROJECT_MORDEN_API AMordenTrainingDummy : public AActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	AMordenTrainingDummy();

	//[허수아비 피해] 전달된 피해를 받아 체력을 감소시킨다.
	virtual float TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;

protected:

	//[허수아비 외형] 블루프린트에서 테스트용 메시를 지정한다.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Training")
	UStaticMeshComponent* DummyMesh;

	//[허수아비 체력] 블루프린트에서 설정할 최대 체력.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Training", meta=(ClampMin="1.0", UIMin="1.0"))
	float MaxHealth = 100.f;

	//[허수아비 체력] 피해를 받을 때 줄어다는 현재 체력.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Training")
	float CurrentHealth = 0.f;

	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

};
