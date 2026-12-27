#include "MordenMotion.h"
#include "ChaosClothAsset/ClothComponent.h"
#include "ChaosClothAsset/ClothAsset.h"
#include "ChaosClothAsset/ClothAssetInteractor.h"
#include "Animation/AnimInstanceProxy.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimationPoseData.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SCS_Node.h"
#include "Engine/SimpleConstructionScript.h"
#include "Engine/BlueprintGeneratedClass.h"
#include "Engine/SkeletalMesh.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"

namespace
{
const FName Slot(TEXT("DefaultSlot"));

//[기본 포즈] 전투 몽타주 사이에는 각 캐릭터의 대기 자세를 사용한다.
struct FMordenMotionProxy final : FAnimInstanceProxy
{
    explicit FMordenMotionProxy(UAnimInstance* Instance) : FAnimInstanceProxy(Instance) {}
    float Weight = 0.f, Source = 1.f, Total = 0.f;
    UAnimSequence* Idle = nullptr;
    virtual void Initialize(UAnimInstance* Instance) override
    {
        FAnimInstanceProxy::Initialize(Instance);
        RegisterSlotNodeWithAnimInstance(Slot);
    }
    virtual void PreUpdate(UAnimInstance* Instance, float Delta) override
    {
        FAnimInstanceProxy::PreUpdate(Instance, Delta);
        auto* Montage = CastChecked<UMordenMotion>(Instance)->Clip(TEXT("Idle"));
        Idle = Montage ? Cast<UAnimSequence>(Montage->SlotAnimTracks[0].AnimTrack.AnimSegments[0].GetAnimReference()) : nullptr;
    }
    virtual void Update(float Delta) override
    {
        GetSlotWeight(Slot, Weight, Source, Total);
        UpdateSlotNodeWeight(Slot, Weight, 1.f);
    }
    virtual bool Evaluate(FPoseContext& Output) override
    {
        FPoseContext Base(Output);
        Base.ResetToRefPose();
        FAnimationPoseData Input(Base), Result(Output);
        if (Idle && Source > 0.f)
        {
            Idle->GetAnimationPose(Input, FAnimExtractContext(0.0));
        }
        SlotEvaluatePose(Slot, Input, Source, Result, Weight, Total);
        return true;
    }
};

template<class T> T* Asset(FString Path)
{
    return LoadObject<T>(nullptr, *(Path + TEXT(".") + FPackageName::GetShortName(Path)));
}
}

FAnimInstanceProxy* UMordenMotion::CreateAnimInstanceProxy() { return new FMordenMotionProxy(this); }
void UMordenMotion::DestroyAnimInstanceProxy(FAnimInstanceProxy* Proxy) { delete Proxy; }

UMordenMotion* UMordenMotion::Apply(ACharacter* Owner, bool bBoss)
{
    if (!Owner->GetWorld()->GetMapName().EndsWith(TEXT("L_Morden_Main")))
    {
        return nullptr;
    }

    auto* Body = Asset<USkeletalMesh>(bBoss ? TEXT("/Game/ProjectMorden/Characters/Boss/Meshes/SK_Morden") : TEXT("/Game/ProjectMorden/Characters/Player/Meshes/SK_Player"));
    auto* Sword = Asset<UStaticMesh>(bBoss ? TEXT("/Game/ProjectMorden/Weapons/Boss/SM_MordenSword") : TEXT("/Game/ProjectMorden/Weapons/Player/SM_PlayerSword"));
    auto* Rig = LoadClass<ACharacter>(nullptr, bBoss ? TEXT("/Game/ProjectMorden/Characters/Boss/BP_MordenRig.BP_MordenRig_C")
        : TEXT("/Game/ProjectMorden/Characters/Player/BP_PlayerRig.BP_PlayerRig_C"));
    if (!ensure(Body && Sword && Rig && (Body->FindSocket(TEXT("weapon_r")) || Body->GetRefSkeleton().FindBoneIndex(TEXT("weapon_r")) != INDEX_NONE)))
    {
        return nullptr;
    }

    TMap<FName,UAnimMontage*> Loaded;
    auto Add = [&](FName Key, const TCHAR* Name, bool Loop = false, bool Hold = false)
    {
        FString Path(Name);
        auto* Sequence = Asset<UAnimSequence>(Path);
        if (!ensure(Sequence && Sequence->GetSkeleton() == Body->GetSkeleton())) { return false; }
        auto* Montage = UAnimMontage::CreateSlotAnimationAsDynamicMontage(Sequence, Slot,
            Key == TEXT("Strike") ? 0.15f : (Key == TEXT("Thrust") ? 0.1f : 0.08f), 0.1f, 1.f, Loop ? 100 : 1);
        if (!Montage) { return false; }
        Montage->bEnableAutoBlendOut = !Hold;
        Loaded.Add(Key, Montage);
        return true;
    };
    const bool Ready = bBoss ?
        Add(TEXT("Idle"), TEXT("/Game/ProjectMorden/Animations/Boss/A_Boss_Idle"), true)
        && Add(TEXT("Move"), TEXT("/Game/ProjectMorden/Animations/Boss/A_Boss_Move"), true)
        && Add(TEXT("Attack"), TEXT("/Game/ProjectMorden/Animations/Boss/A_Boss_Attack"))
        && Add(TEXT("Parry"), TEXT("/Game/ProjectMorden/Animations/Boss/A_Boss_Parry"))
        && Add(TEXT("Hit"), TEXT("/Game/ProjectMorden/Animations/Boss/A_Boss_Hit"))
        && Add(TEXT("Death"), TEXT("/Game/ProjectMorden/Animations/Boss/A_Boss_Death"), false, true)
        && Add(TEXT("Tell"), TEXT("/Game/ProjectMorden/Animations/Boss/A_Boss_Tell"), false, true)
        && Add(TEXT("Run"), TEXT("/Game/ProjectMorden/Animations/Boss/A_Boss_Run"), true)
        //[돌진 일격] 회수 시작까지 검을 바닥에 둬서 대기 자세가 중간에 섞이지 않게 한다.
        && Add(TEXT("Strike"), TEXT("/Game/ProjectMorden/Animations/Boss/A_Boss_Strike"), false, true)
        && Add(TEXT("Recover"), TEXT("/Game/ProjectMorden/Animations/Boss/A_Boss_Recover"))
        : Add(TEXT("Idle"), TEXT("/Game/ProjectMorden/Animations/Player/A_Player_Idle"), true)
        && Add(TEXT("Move"), TEXT("/Game/ProjectMorden/Animations/Player/A_Player_Move"), true)
        && Add(TEXT("Crouch"), TEXT("/Game/ProjectMorden/Animations/Player/A_Player_Crouch"), true)
        && Add(TEXT("LowMove"), TEXT("/Game/ProjectMorden/Animations/Player/A_Player_LowMove"), true)
        && Add(TEXT("Jump"), TEXT("/Game/ProjectMorden/Animations/Player/A_Player_Jump"))
        && Add(TEXT("Air"), TEXT("/Game/ProjectMorden/Animations/Player/A_Player_Air"), false, true)
        && Add(TEXT("Land"), TEXT("/Game/ProjectMorden/Animations/Player/A_Player_Land"))
        && Add(TEXT("Roll"), TEXT("/Game/ProjectMorden/Animations/Player/A_Player_Roll"))
        && Add(TEXT("Attack"), TEXT("/Game/ProjectMorden/Animations/Player/A_Player_Attack"))
        && Add(TEXT("Parry"), TEXT("/Game/ProjectMorden/Animations/Player/A_Player_Parry"))
        && Add(TEXT("Recoil"), TEXT("/Game/ProjectMorden/Animations/Player/A_Player_Recoil"))
        && Add(TEXT("Thrust"), TEXT("/Game/ProjectMorden/Animations/Player/A_Player_Thrust"))
        && Add(TEXT("Hit"), TEXT("/Game/ProjectMorden/Animations/Player/A_Player_Hit"))
        && Add(TEXT("Death"), TEXT("/Game/ProjectMorden/Animations/Player/A_Player_Death"), false, true);
    if (!Ready) { return nullptr; }

    //[메시 교체] 기존 캡슐과 전투 코드를 유지하고 보스의 기존 1.5배 확대만 메시에서 상쇄한다.
    auto* Mesh = Owner->GetMesh();
    Mesh->SetAnimInstanceClass(nullptr);
    Mesh->EmptyOverrideMaterials();
    Mesh->SetSkeletalMesh(Body);
    Mesh->SetRelativeTransform(FTransform(FRotator(0, bBoss ? 180 : -90, 0),
        FVector(0,0,bBoss ? -137 : -92) / Owner->GetActorScale3D(), FVector::OneVector / Owner->GetActorScale3D()));
    Mesh->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
    Mesh->SetAnimInstanceClass(StaticClass());
    auto* Anim = CastChecked<UMordenMotion>(Mesh->GetAnimInstance());
    Anim->SetRootMotionMode(ERootMotionMode::IgnoreRootMotion);
    for (const auto& Pair : Loaded) { Anim->Clips.Add(Pair.Key, Pair.Value); }

    //[검 장착] 전달본의 검은 로컬 Z축이 칼끝 방향이다.
    for (auto* Part : TInlineComponentArray<UStaticMeshComponent*>(Owner))
    {
        if (!Part->GetName().Contains(TEXT("Sword"))) { continue; }
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetStaticMesh(Sword);
        Part->EmptyOverrideMaterials();
        //[검 장착 설정 유지] 올바른 소켓에 연결된 검은 블루프린트나 배치 액터에서 조정한 상대 변환을 보존한다.
        if (Part->GetAttachParent() != Mesh || Part->GetAttachSocketName() != TEXT("weapon_r"))
        {
            Part->AttachToComponent(Mesh, FAttachmentTransformRules::SnapToTargetIncludingScale, TEXT("weapon_r"));
        }
        for (USceneComponent* Point : Part->GetAttachChildren())
        {
            if (Point->GetName().Contains(TEXT("Trace")))
            {
                if (Point->GetName().Contains(TEXT("End"))) { Anim->TraceEnd = Point; }
                else { Anim->TraceStart = Point; }
                Point->SetRelativeLocation(FVector(0,0,Point->GetName().Contains(TEXT("End")) ? (bBoss ? 153 : 102) : 0));
            }
        }
    }

    //[천 연결] 원본 블루프린트에서 천 설정과 재질을 복제한 뒤 몸의 자세를 따라가게 한다.
    auto* BP = Cast<UBlueprintGeneratedClass>(Rig);
    if (BP && BP->SimpleConstructionScript)
    {
        for (auto* Node : BP->SimpleConstructionScript->GetAllNodes())
        {
            if (!Node->GetVariableName().ToString().EndsWith(TEXT("_Cloth"))) { continue; }
            auto* Template = Cast<USkinnedMeshComponent>(Node->GetActualComponentTemplate(BP));
            if (!Template) { continue; }
            //[천 재사용] 블루프린트 기본 모델에 연결된 천을 그대로 사용하고, 없을 때만 원본에서 생성한다.
            USkinnedMeshComponent* Cloth = nullptr;
            for (auto* Part : TInlineComponentArray<USkinnedMeshComponent*>(Owner))
            {
                if (Part->GetFName() == Node->GetVariableName())
                {
                    Cloth = Part;
                    break;
                }
            }
            if (!Cloth)
            {
                Cloth = NewObject<USkinnedMeshComponent>(Owner, Template->GetClass(), Node->GetVariableName(), RF_Transient, Template);
                Cloth->SetupAttachment(Mesh);
                Cloth->SetRelativeTransform(FTransform::Identity);
                Cloth->SetLeaderPoseComponent(Mesh);
                Cloth->RegisterComponent();
            }
            else
            {
                Cloth->AttachToComponent(Mesh, FAttachmentTransformRules::SnapToTargetIncludingScale);
                Cloth->SetRelativeTransform(FTransform::Identity);
                Cloth->SetLeaderPoseComponent(Mesh, true);
            }
        }
    }
    if (bBoss)
    {
        for (auto* Part : TInlineComponentArray<UChaosClothComponent*>(Owner))
        {
            Anim->Outfits.Add(Part->GetFName(), Cast<UChaosClothAsset>(Part->GetAsset()));
        }
        Anim->Outfits.Add(TEXT("Cloak_Cloth_dash"), Asset<UChaosClothAsset>(TEXT("/Game/ProjectMorden/Characters/Boss/Cloth/S207_r1/CA_S207_v6_dash")));
        Anim->Outfits.Add(TEXT("Tabard_Cloth_dash"), Asset<UChaosClothAsset>(TEXT("/Game/ProjectMorden/Characters/Boss/Cloth/S197/CA_S197_v2_dash")));
    }
    Anim->UpdateMovement(Owner);
    return Anim;
}

//[빠른 이동] 플레이어 망토의 중력과 감쇠를 복원하고 보스는 일반용과 돌진용 천을 교체한다.
void UMordenMotion::FastCloth(bool bActive)
{
    for (auto* Part : TInlineComponentArray<UChaosClothComponent*>(GetOwningActor()))
    {
        if (Part->GetFName() == TEXT("Cape_Cloth"))
        {
            if (auto* Properties = Part->GetClothOutfitInteractor())
            {
                const float Gravity = bActive ? 2.7f : 1.5f;
                const float Damping = bActive ? 0.15f : 0.05f;
                Properties->SetWeightedFloatPropertyValue(TEXT("GravityScale"), -1, FVector2D(Gravity, Gravity));
                Properties->SetWeightedFloatPropertyValue(TEXT("DampingCoefficient"), -1, FVector2D(Damping, Damping));
            }
        }
        else if (auto* Outfit = Outfits.FindRef(bActive ? FName(*(Part->GetName() + TEXT("_dash"))) : Part->GetFName()).Get())
        {
            if (Outfit != Part->GetAsset())
            {
                Part->SetAsset(Outfit);
                Part->SetLeaderPoseComponent(GetSkelMeshComponent(), true);
            }
        }
    }
}

void UMordenMotion::Play(FName Key, float Rate)
{
    if (auto* Action = Clip(Key))
    {
        Montage_Play(Action, Rate);
    }
}

void UMordenMotion::UpdateMovement(ACharacter* Owner)
{
    if (Clip(TEXT("Recoil")) && Montage_IsPlaying(Clip(TEXT("Recoil"))) && Montage_GetPosition(Clip(TEXT("Recoil"))) < 0.43f
        && Owner->GetVelocity().SizeSquared2D() < 4.f) { return; }
    const bool Moving = Owner->GetVelocity().SizeSquared2D() > 4.f;
    const bool Falling = Owner->GetCharacterMovement()->IsFalling() && Clip(TEXT("Air"));
    FName Next = Moving ? TEXT("Move") : TEXT("Idle");
    if (Falling)
    {
        Next = Owner->GetVelocity().Z > 0 && MovementKey != TEXT("Air") &&
            (MovementKey != TEXT("Jump") || Montage_IsPlaying(Clip(TEXT("Jump")))) ? TEXT("Jump") : TEXT("Air");
    }
    else if (MovementKey == TEXT("Air") || MovementKey == TEXT("Jump") ||
        (MovementKey == TEXT("Land") && !Moving && Montage_IsPlaying(Clip(TEXT("Land")))))
    {
        Next = TEXT("Land");
    }
    else if (Owner->bIsCrouched) { Next = Moving ? TEXT("LowMove") : TEXT("Crouch"); }
    if (Next != MovementKey || !Montage_IsActive(Clip(Next)))
    {
        MovementKey = Next;
        Play(Next);
    }
}

bool UMordenMotion::InWindow(UAnimMontage* Action, float Open, float Close)
{
    if (!Action || !Montage_IsPlaying(Action)) { return false; }
    const float Time = Montage_GetPosition(Action);
    const float Before = LastTime;
    LastTime = Time;
    if (!TraceStart.IsValid() || !TraceEnd.IsValid()) { return false; }
    OldStart = LastStart;
    OldEnd = LastEnd;
    LastStart = TraceStart->GetComponentLocation();
    LastEnd = TraceEnd->GetComponentLocation();
    From = To = 1.f;
    if (Before < 0.f || Time <= Before) { return Time >= Open && Time <= Close; }
    if (Before > Close || Time < Open) { return false; }
    From = FMath::Max(0.f, (Open - Before) / (Time - Before));
    To = FMath::Min(1.f, (Close - Before) / (Time - Before));
    return true;
}

//[검 궤적] 프레임 사이에서 판정 시간과 겹치는 부분만 반경 5cm 간격으로 나눠 검사한다.
void UMordenMotion::SampleBlade(const FVector& Start, const FVector& End, TFunctionRef<bool(FVector, FVector)> Trace) const
{
    const double Travel = FMath::Max((Start - OldStart).Size(), (End - OldEnd).Size());
    const int32 Steps = FMath::Clamp(FMath::CeilToInt(Travel * (To - From) / 5.0), 0, 128);
    for (int32 Index = 0; Index <= Steps; ++Index)
    {
        const float Alpha = Steps ? FMath::Lerp(From, To, float(Index) / Steps) : To;
        if (Trace(FMath::Lerp(OldStart, Start, Alpha), FMath::Lerp(OldEnd, End, Alpha))) { break; }
    }
}
