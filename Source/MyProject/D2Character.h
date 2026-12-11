#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "InputActionValue.h"
#include "D2Character.generated.h"

class UInputComponent;
class USkeletalMeshComponent;
class UCameraComponent;
class UInputMappingContext;
class UInputAction;

UCLASS(config = Game)
class AD2Character : public ACharacter
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = Camera, meta = (AllowPrivateAccess = "true"))
	UCameraComponent* FirstPersonCameraComponent;

	UPROPERTY(VisibleDefaultsOnly, Category = Mesh)
	USkeletalMeshComponent* FirstPersonMesh;

public:
	AD2Character();

protected:
	virtual void BeginPlay() override;

public:
	virtual void SetupPlayerInputComponent(UInputComponent* InputComponent) override;

	/** ================== หมวด Input ================== */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "D2|Input")
	UInputMappingContext* DefaultMappingContext;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "D2|Input")
	UInputAction* MoveAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "D2|Input")
	UInputAction* LookAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "D2|Input")
	UInputAction* JumpAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "D2|Input")
	UInputAction* SprintAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "D2|Input")
	UInputAction* CrouchAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "D2|Input")
	UInputAction* FireAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "D2|Input")
	UInputAction* ReloadAction;

	/** ================== หมวด Movement ================== */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "D2|Movement")
	float WalkSpeed = 600.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "D2|Movement")
	float SprintSpeed = 900.0f;

	/** ================== หมวด Weapon (Point Blank Style) ================== */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "D2|Weapon")
	float FireRate = 0.09f; // ความเร็วรัวกระสุน (วินาที/นัด)

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "D2|Weapon")
	float VerticalRecoil = 0.45f; // แรงดีดเงยขึ้นต่อนัด

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "D2|Weapon")
	float HorizontalRecoil = 0.2f; // แรงดีดส่ายซ้าย-ขวา

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "D2|Weapon")
	int32 MaxAmmo = 30;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "D2|Weapon")
	int32 CurrentAmmo = 30;

protected:
	void Move(const FInputActionValue& Value);
	void Look(const FInputActionValue& Value);
	void StartSprint();
	void StopSprint();
	void StartCrouch();
	void StopCrouch();

	FTimerHandle FireTimerHandle;
	void StartFire();
	void StopFire();
	void FireShot();
	void Reload();

public:
	USkeletalMeshComponent* GetFirstPersonMesh() const { return FirstPersonMesh; }
	UCameraComponent* GetFirstPersonCameraComponent() const { return FirstPersonCameraComponent; }
};