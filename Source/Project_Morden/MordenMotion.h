#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "MordenMotion.generated.h"

//[전달본 동작] 기존 전투 코드의 몽타주 종료 콜백과 새 스켈레톤을 연결한다.
UCLASS()
class PROJECT_MORDEN_API UMordenMotion : public UAnimInstance
{
    GENERATED_BODY()
public:
    static UMordenMotion* Apply(ACharacter* Owner, bool bBoss);
    UAnimMontage* Clip(FName Key) const { return Clips.FindRef(Key); }
    void Play(FName Key, float Rate = 1.f);
    void FastCloth(bool bActive);
    void UpdateMovement(ACharacter* Owner);
    bool InWindow(UAnimMontage* Action, float Open, float Close);
    void ResetWindow() { LastTime = -1.f; }
    void SampleBlade(const FVector& Start, const FVector& End, TFunctionRef<bool(FVector, FVector)> Trace) const;

protected:
    virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override;
    virtual void DestroyAnimInstanceProxy(FAnimInstanceProxy* Proxy) override;

private:
    UPROPERTY(Transient)
    TMap<FName, TObjectPtr<UAnimMontage>> Clips;
    UPROPERTY(Transient)
    TMap<FName, TObjectPtr<class UChaosClothAsset>> Outfits;
    FName MovementKey;
    float LastTime = -1.f;
    float From = 1.f;
    float To = 1.f;
    FVector LastStart = FVector::ZeroVector;
    FVector LastEnd = FVector::ZeroVector;
    FVector OldStart = FVector::ZeroVector;
    FVector OldEnd = FVector::ZeroVector;
    TWeakObjectPtr<USceneComponent> TraceStart;
    TWeakObjectPtr<USceneComponent> TraceEnd;
};
