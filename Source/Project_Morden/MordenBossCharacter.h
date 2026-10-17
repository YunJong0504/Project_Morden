// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "MordenBossCharacter.generated.h"

UCLASS()
class PROJECT_MORDEN_API AMordenBossCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	// Sets default values for this character's properties
	AMordenBossCharacter();

	//[보스 피해] 전달된 피해를 받아 현재 체력을 감소시킨다.
	virtual float TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;

protected:
	//[보스 체력] 임시 전투 테스트에 사용할 최대 체력.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Combat", meta=(ClampMin="1.0", UIMin="1.0"))
	float MaxHealth = 100.f;

	//[보스 체력] 피해를 받은 뒤 남아 있는 현재 체력
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Combat")
	float CurrentHealth = 0.f;

	//[보스 사망 상태] 체력이 소진된 뒤 공격과 추가 피해 처리를 막는 기준.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Combat")
	bool bIsDead = false;

	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

	// Called to bind functionality to input
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

};
