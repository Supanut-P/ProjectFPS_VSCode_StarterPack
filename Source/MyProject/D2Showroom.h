#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Styling/SlateBrush.h"
#include "D2Showroom.generated.h"

struct FD2Item;

// A local photo stage. Nothing in the warehouse or on the network references it.
UCLASS()
class AD2Showroom : public AActor
{
	GENERATED_BODY()
public:
	AD2Showroom();
	const FSlateBrush* Thumbnail(const FD2Item& Item);
	const FSlateBrush* Display(const FD2Item& Item, int32 Skin, bool bCharacter);
	void Turn(float Degrees);
private:
	UPROPERTY() TObjectPtr<class USceneCaptureComponent2D> Camera;
	UPROPERTY() TObjectPtr<class USkeletalMeshComponent> Body;
	UPROPERTY() TObjectPtr<class UStaticMeshComponent> Model;
	UPROPERTY() TObjectPtr<class UAnimSequence> Pose;
	UPROPERTY() FSlateBrush Preview;
	UPROPERTY() TMap<FName,FSlateBrush> Cards;
	float Heading = 0;
	void Render(const FD2Item& Item,int32 Skin,bool bCharacter, FSlateBrush& Brush, int32 Width,int32 Height);
};
