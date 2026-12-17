#include "D2Pose.h"
#include "Animation/AnimSingleNodeInstanceProxy.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "TwoBoneIK.h"

struct FDockPoseProxy final : FAnimSingleNodeInstanceProxy
{
	using FAnimSingleNodeInstanceProxy::FAnimSingleNodeInstanceProxy;
	float Crouch = 0.f;
	float Air = 0.f;

	// Read replicated movement on the game thread. Evaluation can run on a worker.
	virtual void PreUpdate(UAnimInstance* Instance, float Delta) override
	{
		FAnimSingleNodeInstanceProxy::PreUpdate(Instance, Delta);
		const auto* Owner = Cast<ACharacter>(Instance->TryGetPawnOwner());
		if (!Owner) return;
		const bool Falling = Owner->GetCharacterMovement()->IsFalling();
		Crouch = FMath::FInterpConstantTo(Crouch, Owner->bIsCrouched && !Falling ? 1.f : 0.f, Delta, 6.f);
		Air = FMath::FInterpConstantTo(Air, Falling ? 1.f : 0.f, Delta, Falling ? 5.f : 10.f);
	}

	virtual bool Evaluate(FPoseContext& Output) override
	{
		if (!FAnimSingleNodeInstanceProxy::Evaluate(Output)) return false;
		if (Crouch == 0.f && Air == 0.f) return true;
		auto& Pose = Output.Pose;
		const FBoneContainer& Bones = Pose.GetBoneContainer();
		auto Find = [&Bones](FName Name)
		{
			const int32 Index = Bones.GetPoseBoneIndexForBoneName(Name);
			return Index == INDEX_NONE ? FCompactPoseBoneIndex(INDEX_NONE) : Bones.MakeCompactPoseIndex(FMeshPoseBoneIndex(Index));
		};
		const auto Hip = Find(TEXT("pelvis"));
		const FCompactPoseBoneIndex Feet[] = { Find(TEXT("foot_l")), Find(TEXT("foot_r")) };
		if (!Hip.IsValid() || !Feet[0].IsValid() || !Feet[1].IsValid()) return true;
		FCSPose<FCompactPose> Original;
		Original.InitPose(Pose);
		const auto Root = Pose.GetParentBoneIndex(Hip);
		if (!Root.IsValid()) return true;
		FTransform Pelvis = Original.GetComponentSpaceTransform(Hip);
		// Mesh forward is +Y. Sit back as the hips drop, holding each authored foot contact.
		const FVector Shift = FVector(0, -12, -49) * Crouch;
		Pelvis.AddToTranslation(Shift);
		Pose[Hip] = Pelvis.GetRelativeTransform(Original.GetComponentSpaceTransform(Root));
		for (const auto Foot : Feet)
		{
			const auto Calf = Pose.GetParentBoneIndex(Foot);
			const auto Thigh = Pose.GetParentBoneIndex(Calf);
			FTransform Upper = Original.GetComponentSpaceTransform(Thigh);
			FTransform Lower = Original.GetComponentSpaceTransform(Calf);
			FTransform Boot = Original.GetComponentSpaceTransform(Foot);
			const bool Left = Foot == Feet[0];
			const FVector Goal = Boot.GetLocation() + (Left ? FVector(0, 7, 22) : FVector(0, -9, 11)) * Air;
			const FVector Pole = Upper.GetLocation() + FVector(Left ? 32 : -32, 94, 0);
			Upper.AddToTranslation(Shift);
			Lower.AddToTranslation(Shift);
			Boot.AddToTranslation(Shift);
			AnimationCore::SolveTwoBoneIK(Upper, Lower, Boot, Pole, Goal, false, 1., 1.);
			Pose[Thigh] = Upper.GetRelativeTransform(Pelvis);
			Pose[Calf] = Lower.GetRelativeTransform(Upper);
			Pose[Foot] = Boot.GetRelativeTransform(Lower);
		}
		return true;
	}
};

FAnimInstanceProxy* UD2Pose::CreateAnimInstanceProxy()
{
	return new FDockPoseProxy(this);
}
