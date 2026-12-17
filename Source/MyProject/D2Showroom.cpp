#include "D2Showroom.h"
#include "D2Profile.h"
#include "Animation/AnimSequence.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

AD2Showroom::AD2Showroom()
{
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Stage"));
	Camera = CreateDefaultSubobject<USceneCaptureComponent2D>(TEXT("Photo"));
	Camera->SetupAttachment(RootComponent);
	Camera->PrimitiveRenderMode = ESceneCapturePrimitiveRenderMode::PRM_UseShowOnlyList;
	Camera->CaptureSource = ESceneCaptureSource::SCS_FinalColorLDR;
	Camera->bCaptureEveryFrame = false;
	Camera->bCaptureOnMovement = false;
	Camera->FOVAngle = 35;
	Camera->ShowFlags.SetFog(false);
	Camera->ShowFlags.SetAtmosphere(false);
	Camera->ShowFlags.SetMotionBlur(false);
	Camera->PostProcessSettings.bOverride_ColorContrast = true;
	Camera->PostProcessSettings.ColorContrast = FVector4(1,1,1,1.16f);
	Body = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("Manny"));
	Model = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Product"));
	for (UMeshComponent* Part : {static_cast<UMeshComponent*>(Body),static_cast<UMeshComponent*>(Model)})
	{
		Part->SetupAttachment(RootComponent);
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Part->SetCastShadow(false);
		Part->SetVisibleInSceneCaptureOnly(true);
	}
	Body->SetSkeletalMesh(ConstructorHelpers::FObjectFinder<USkeletalMesh>(
		TEXT("/Game/Dawn/Operator/SKM_Dock07")).Object);
	Pose = ConstructorHelpers::FObjectFinder<UAnimSequence>(
		TEXT("/Game/Characters/Mannequins/Anims/Rifle/MF_Rifle_Idle_ADS")).Object;
	auto Light = [this](const TCHAR* Name, FVector Pos, FLinearColor Color, float Gain)
	{
		auto* Lamp = CreateDefaultSubobject<UPointLightComponent>(Name);
		Lamp->SetupAttachment(RootComponent);
		Lamp->SetMobility(EComponentMobility::Movable);
		Lamp->SetRelativeLocation(Pos);
		Lamp->SetLightColor(Color);
		Lamp->SetCastShadows(false);
		Lamp->SetAttenuationRadius(490);
		Lamp->SetIntensityUnits(ELightUnits::Candelas);
		Lamp->SetIntensity(Gain);
	};
	Light(TEXT("Softbox"),{-130,-90,115},{.87f,.94f,1},4.1f);
	Light(TEXT("Rim"),{80,65,80},{1,.61f,.32f},6.2f);
	Light(TEXT("Fill"),{-54,90,-40},{.3f,.61f,.91f},.95f);
}

void AD2Showroom::Render(const FD2Item& Item,int32 Skin,bool bCharacter,
	FSlateBrush& Brush,int32 Width,int32 Height)
{
	auto* Target = Cast<UTextureRenderTarget2D>(Brush.GetResourceObject());
	if (!Target || Target->SizeX != Width || Target->SizeY != Height)
	{
		Target = NewObject<UTextureRenderTarget2D>(this);
		Target->ClearColor = FLinearColor::Black;
		Target->InitCustomFormat(Width,Height,PF_B8G8R8A8,false);
		Brush.SetResourceObject(Target);
		Brush.ImageSize = FVector2f(Width,Height);
		Brush.DrawAs = ESlateBrushDrawType::Image;
	}
	Camera->TextureTarget = Target;
	Camera->ClearShowOnlyComponents();
	Camera->ShowOnlyComponent(Model);
	Model->SetStaticMesh(Item.Model);
	auto* Paint = UMaterialInstanceDynamic::Create(Item.Model->GetMaterial(0),this);
	Paint->SetVectorParameterValue(TEXT("Finish"),Dock::Color(Skin));
	Model->SetMaterial(0,Paint);
	if (bCharacter)
	{
		Body->SetRelativeLocationAndRotation(FVector(0,0,-114),FRotator(0,51,0));
		Body->PlayAnimation(Pose,true);
		Body->TickAnimation(0,false);
		Body->RefreshBoneTransforms();
		Camera->ShowOnlyComponent(Body);
		Model->SetRelativeLocationAndRotation(FVector(-42,19,30),FRotator(0,141,0));
		Camera->SetRelativeLocationAndRotation(FVector(-325,0,-10),FRotator(-2,0,0));
	}
	else
	{
		const auto Size = Item.Model->GetBounds().BoxExtent;
		const double Dist = FMath::Max(Size.X*4.,Size.Z*4.*Width/Height);
		Camera->SetRelativeLocationAndRotation(FVector(-Dist,0,Dist*.18),FRotator(-10,0,0));
		Model->SetRelativeLocationAndRotation(FVector::ZeroVector,FRotator(0,Heading,0));
	}
	Camera->CaptureScene();
}

const FSlateBrush* AD2Showroom::Thumbnail(const FD2Item& Item)
{
	if (!Cards.Contains(Item.Code))
	{
		Cards.Reserve(24);
		Heading = 90;
		Render(Item,0,false,Cards.Add(Item.Code),256,112);
	}
	return &Cards.FindChecked(Item.Code);
}

const FSlateBrush* AD2Showroom::Display(const FD2Item& Item,int32 Skin,bool bCharacter)
{
	Heading = 106;
	Render(Item,Skin,bCharacter,Preview,bCharacter ? 640 : 896,bCharacter ? 640 : 448);
	return &Preview;
}

void AD2Showroom::Turn(float Degrees)
{
	Heading = FMath::Fmod(Heading+Degrees,360.f);
	Model->SetRelativeRotation(FRotator(0,Heading,0));
	Camera->CaptureScene();
}
