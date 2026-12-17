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
struct FD2Item;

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
	virtual void PawnClientRestart() override;
	virtual void OnRep_PlayerState() override;
	virtual void PossessedBy(AController* NewController) override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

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

	UPROPERTY(Replicated, VisibleAnywhere, BlueprintReadOnly, Category = "D2|Weapon")
	int32 CurrentAmmo = 30;

	UPROPERTY(Replicated, BlueprintReadOnly) int32 Health = 100;
	UPROPERTY() TObjectPtr<UStaticMesh> PracticeMesh;
	UPROPERTY() TObjectPtr<UStaticMesh> PracticeBeacon;
	UPROPERTY() TObjectPtr<UMaterialInterface> PracticeMaterial;
	UFUNCTION(Client, Unreliable) void ClientConfirm();
	void Freeze();
	void ApplyKit();
	const FD2Item* ActiveItem() const;
	bool Secondary() const { return bSecondary; }
	void ChoosePrimary();
	void ChooseSecondary();
	double ConfirmUntil = 0;

protected:
	void Move(const FInputActionValue& Value);
	void StartJump();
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
	UFUNCTION(Server, Reliable) void ServerSlot(bool bUseSecond);
	UFUNCTION() void OnRep_Slot();
	UPROPERTY(ReplicatedUsing=OnRep_Slot) bool bSecondary = false;
	UPROPERTY() TObjectPtr<class UStaticMeshComponent> ViewModel;
	UPROPERTY() TObjectPtr<class UStaticMeshComponent> Gloves;
	UPROPERTY() TObjectPtr<class UStaticMeshComponent> ThirdModel;
	UPROPERTY() TObjectPtr<class UAnimSequence> IdlePose;
	UPROPERTY() TObjectPtr<class UAnimSequence> JogPose;
	UPROPERTY() TObjectPtr<class UBlendSpace> Locomotion;
	FVector Gait = FVector::ZeroVector;
	int32 Reserves[2] = {0,0};
	double SwitchAt = -1;
	double PulseAt = -1;
	double RefillAt = -1;
	bool bJogging = false;
	bool CanAct() const;
	UFUNCTION(Server, Reliable) void ServerSprint(bool bEnabled);
	UFUNCTION(Server, Unreliable) void ServerTag();
	UFUNCTION(Server, Reliable) void ServerRefill();
	UFUNCTION(NetMulticast, Unreliable) void MulticastPulse();
	UPROPERTY() TObjectPtr<class USoundBase> PulseSound;
	UPROPERTY() TObjectPtr<class USoundBase> ConfirmSound;
	UPROPERTY() TObjectPtr<class USoundBase> StepSound;
	double NextPulse = 0;
	double NextStep = 0;

public:
	USkeletalMeshComponent* GetFirstPersonMesh() const { return FirstPersonMesh; }
	UCameraComponent* GetFirstPersonCameraComponent() const { return FirstPersonCameraComponent; }
};
