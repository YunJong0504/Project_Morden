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
    if (!Owner->GetWorld()->GetMapName().EndsWith(TEXT("L_Morden_Main_20261225")))
    {
        return nullptr;
    }

    const FString Root = TEXT("/Game/ProjectMorden/YOONG/");
    auto* Body = Asset<USkeletalMesh>(Root + TEXT("_Test/Final_20261225/") +
        (bBoss ? TEXT("SK_Morden_v5_withMetal_r2") : TEXT("SK_Park_v06")));
    auto* Sword = Asset<UStaticMesh>(Root + (bBoss ? TEXT("_Test/Wave_20261222/KingSword_v32/SM_KingSword_v32")
        : TEXT("_Test/Park_S187/Sword_v13/SM_PlayerGreatsword_c6_v13")));
    auto* Rig = LoadClass<ACharacter>(nullptr, bBoss ? TEXT("/Game/ProjectMorden/YOONG/Characters/Boss/BP_Morden_M1a.BP_Morden_M1a_C")
        : TEXT("/Game/ProjectMorden/YOONG/Characters/Player/BP_Player_M1a.BP_Player_M1a_C"));
    if (!ensure(Body && Sword && Rig && (Body->FindSocket(TEXT("weapon_r")) || Body->GetRefSkeleton().FindBoneIndex(TEXT("weapon_r")) != INDEX_NONE)))
    {
        return nullptr;
    }

    TMap<FName,UAnimMontage*> Loaded;
    auto Add = [&](FName Key, const TCHAR* Name, bool Loop = false, bool Hold = false)
    {
        FString Path(Name);
        if (!Path.StartsWith(TEXT("/Game/")))
        {
            Path = Root + TEXT("_Test/S172_20261224/") + Path;
        }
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
        Add(TEXT("Idle"), TEXT("/Game/ProjectMorden/YOONG/_Test/Wave_20261222/Morden/A_Boss_Idle_Combat_v18_s58_s91"), true)
        && Add(TEXT("Move"), TEXT("A_Boss_Walk_Fwd_s94_v8_s109_v6_s136_v2_s91"), true)
        && Add(TEXT("Attack"), TEXT("A_Boss_Slam_s59v8b_s116_v1_s91"))
        && Add(TEXT("Parry"), TEXT("A_Boss_Parried_v36_s86v2_s105_v1_s91"))
        && Add(TEXT("Hit"), TEXT("A_Boss_Hit_Thrust_v17_s87v3_s105_v1_s91"))
        && Add(TEXT("Death"), TEXT("A_Boss_Death_s61v31b_s139_v17_s91"), false, true)
        && Add(TEXT("Tell"), TEXT("A_Boss_Dash_Tell_s47v8b_s41b_s98_v8_s91"), false, true)
        && Add(TEXT("Run"), TEXT("A_Boss_Dash_Run_S155_v6"), true)
        //[돌진 일격] 회수 시작까지 검을 바닥에 둬서 대기 자세가 중간에 섞이지 않게 한다.
        && Add(TEXT("Strike"), TEXT("A_Boss_Dash_Strike_S155_v24"), false, true)
        && Add(TEXT("Recover"), TEXT("A_Boss_Dash_Recover_S155_v10"))
        : Add(TEXT("Idle"), TEXT("/Game/ProjectMorden/YOONG/_Test/Wave_20261222/Park/A_P01_Idle_rtg08_bl05_ft_wr01"), true)
        && Add(TEXT("Move"), TEXT("A_P02_Move38_s89_v2"), true)
        && Add(TEXT("Crouch"), TEXT("/Game/ProjectMorden/YOONG/_Test/Wave_20261222/Park/A_P04_CrouchIdle_s78_v2"), true)
        && Add(TEXT("LowMove"), TEXT("A_P05_CrouchWalk_s78_v2b"), true)
        && Add(TEXT("Jump"), TEXT("A_P08_JumpStart_s72_v2_s103_v2"))
        && Add(TEXT("Air"), TEXT("A_P09_JumpAir_s72_v2_s103_v2"), false, true)
        && Add(TEXT("Land"), TEXT("A_P10_JumpLand_s72_v2_s103_v2"))
        && Add(TEXT("Roll"), TEXT("/Game/ProjectMorden/Animations/December/A_P11_Roll_225_ai3d_s43_v03_s103_v2_fin"))
        && Add(TEXT("Attack"), TEXT("A_P12_Attack1_ai3d_s54_v29b_s101_v2"))
        && Add(TEXT("Parry"), TEXT("A_P15_Parry_v42_s50_a15_s106_v2"))
        && Add(TEXT("Recoil"), TEXT("/Game/ProjectMorden/Animations/December/A_Park_ParryRecoil_S155_tail11"))
        && Add(TEXT("Thrust"), TEXT("/Game/ProjectMorden/Animations/December/A_P17_Thrust_s39_a10f_fin_s101_v2"))
        && Add(TEXT("Hit"), TEXT("/Game/ProjectMorden/Animations/December/A_P19_HitFront_ai3d_rc02_ft_s49x_s112_v1"))
        && Add(TEXT("Death"), TEXT("/Game/ProjectMorden/Animations/December/A_P21_Death_v66_s60"), false, true);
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
        Part->AttachToComponent(Mesh, FAttachmentTransformRules::SnapToTargetIncludingScale, TEXT("weapon_r"));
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
            auto* Cloth = NewObject<USkinnedMeshComponent>(Owner, Template->GetClass(), Node->GetVariableName(), RF_Transient, Template);
            Cloth->SetupAttachment(Mesh);
            Cloth->SetRelativeTransform(FTransform::Identity);
            Cloth->SetLeaderPoseComponent(Mesh);
            Cloth->RegisterComponent();
        }
    }
    if (bBoss)
    {
        for (auto* Part : TInlineComponentArray<UChaosClothComponent*>(Owner))
        {
            Anim->Outfits.Add(Part->GetFName(), Cast<UChaosClothAsset>(Part->GetAsset()));
        }
        Anim->Outfits.Add(TEXT("Cloak_Cloth_dash"), Asset<UChaosClothAsset>(Root + TEXT("_Test/Cloak_20261225/S207_r1/CA_S207_v6_dash")));
        Anim->Outfits.Add(TEXT("Tabard_Cloth_dash"), Asset<UChaosClothAsset>(Root + TEXT("_Test/Cloak_20261225/S197/CA_S197_v2_dash")));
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
