#include "D2Character.h"
#include "D2Pose.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/PlayerController.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "Animation/BlendSpace.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Components/InputComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputActionValue.h"
#include "Engine/LocalPlayer.h"
#include "D2Match.h"
#include "D2GameInstance.h"
#include "Engine/World.h"
#include "Engine/StaticMesh.h"
#include "Engine/SkeletalMesh.h"
#include "Animation/AnimInstance.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"
#include "InputMappingContext.h"
#include "InputAction.h"
#include "Net/UnrealNetwork.h"
#include "Sound/SoundBase.h"
#include "TimerManager.h"
#include "Kismet/GameplayStatics.h"

AD2Character::AD2Character()
{
	GetCapsuleComponent()->InitCapsuleSize(42.f, 96.0f);

	FirstPersonCameraComponent = CreateDefaultSubobject<UCameraComponent>(TEXT("FirstPersonCamera"));
	FirstPersonCameraComponent->SetupAttachment(GetCapsuleComponent());
	FirstPersonCameraComponent->SetRelativeLocation(FVector(-10.f, 0.f, 60.f));
	FirstPersonCameraComponent->bUsePawnControlRotation = true;
	FirstPersonCameraComponent->SetEnableFirstPersonScale(true);
	FirstPersonCameraComponent->SetFirstPersonScale(.38f);

	FirstPersonMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("FirstPersonMesh"));
	FirstPersonMesh->SetOnlyOwnerSee(true);
	FirstPersonMesh->SetupAttachment(FirstPersonCameraComponent);
	FirstPersonMesh->bCastDynamicShadow = false;
	FirstPersonMesh->CastShadow = false;
	FirstPersonMesh->SetRelativeLocation(FVector(-30.f, 0.f, -150.f));
	ViewModel = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PulseModel"));
	ViewModel->SetupAttachment(FirstPersonCameraComponent);
	Gloves = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Gloves"));
	Gloves->SetupAttachment(ViewModel);
	Gloves->SetStaticMesh(ConstructorHelpers::FObjectFinder<UStaticMesh>(
		TEXT("/Game/Dawn/Operator/SM_Dock07Gloves")).Object);
	ThirdModel = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("WorldModel"));
	ThirdModel->SetupAttachment(GetCapsuleComponent());
	ThirdModel->SetRelativeLocation(FVector(43,12,47));
	for (auto* Part : {ViewModel.Get(), Gloves.Get(), ThirdModel.Get()})
	{
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Part->SetGenerateOverlapEvents(false);
		Part->SetCastShadow(false);
		Part->SetOnlyOwnerSee(Part != ThirdModel.Get());
		Part->SetOwnerNoSee(Part == ThirdModel.Get());
		if (Part != ThirdModel.Get()) Part->SetFirstPersonPrimitiveType(EFirstPersonPrimitiveType::FirstPerson);
	}

	GetCharacterMovement()->GetNavAgentPropertiesRef().bCanCrouch = true;
	GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;
	bReplicates = true;
	PrimaryActorTick.bCanEverTick = true;
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	static ConstructorHelpers::FObjectFinder<USkeletalMesh> Body(TEXT("/Game/Dawn/Operator/SKM_Dock07"));
	static ConstructorHelpers::FClassFinder<UAnimInstance> Anim(TEXT("/Game/Characters/Mannequins/Anims/Unarmed/ABP_Unarmed"));
	GetMesh()->SetSkeletalMesh(Body.Object);
	GetMesh()->SetAnimInstanceClass(Anim.Class);
	GetMesh()->SetRelativeLocationAndRotation(FVector(0,0,-96), FRotator(0,-90,0));
	GetMesh()->SetOwnerNoSee(true);
	IdlePose = ConstructorHelpers::FObjectFinder<UAnimSequence>(TEXT("/Game/Characters/Mannequins/Anims/Rifle/MF_Rifle_Idle_ADS")).Object;
	JogPose = ConstructorHelpers::FObjectFinder<UAnimSequence>(TEXT("/Game/Characters/Mannequins/Anims/Rifle/Jog/MF_Rifle_Jog_Fwd")).Object;
	Locomotion = ConstructorHelpers::FObjectFinder<UBlendSpace>(TEXT("/Game/Dawn/Animation/BS_DockMotion")).Object;

	DefaultMappingContext = ConstructorHelpers::FObjectFinder<UInputMappingContext>(TEXT("/Game/Input/IMC_Default")).Object;
	MoveAction = ConstructorHelpers::FObjectFinder<UInputAction>(TEXT("/Game/Input/IA_Move")).Object;
	LookAction = ConstructorHelpers::FObjectFinder<UInputAction>(TEXT("/Game/Input/IA_Look")).Object;
	JumpAction = ConstructorHelpers::FObjectFinder<UInputAction>(TEXT("/Game/Input/IA_Jump")).Object;
	SprintAction = ConstructorHelpers::FObjectFinder<UInputAction>(TEXT("/Game/Input/IA_Sprint")).Object;
	CrouchAction = ConstructorHelpers::FObjectFinder<UInputAction>(TEXT("/Game/Input/IA_Crouch")).Object;
	FireAction = ConstructorHelpers::FObjectFinder<UInputAction>(TEXT("/Game/Input/IA_Fire")).Object;
	ReloadAction = ConstructorHelpers::FObjectFinder<UInputAction>(TEXT("/Game/Input/IA_Reload")).Object;
	PracticeMesh = ConstructorHelpers::FObjectFinder<UStaticMesh>(TEXT("/Engine/BasicShapes/Sphere")).Object;
	PracticeBeacon = ConstructorHelpers::FObjectFinder<UStaticMesh>(TEXT("/Game/Dawn/Kit/SM_Beacon")).Object;
	PracticeMaterial = ConstructorHelpers::FObjectFinder<UMaterialInterface>(TEXT("/Game/Dock/M_Hazard02")).Object;
	PulseSound = ConstructorHelpers::FObjectFinder<USoundBase>(TEXT("/Game/Dock/Pulse")).Object;
	ConfirmSound = ConstructorHelpers::FObjectFinder<USoundBase>(TEXT("/Game/Dock/Confirm")).Object;
	StepSound = ConstructorHelpers::FObjectFinder<USoundBase>(TEXT("/Game/Dock/Step")).Object;
}

void AD2Character::BeginPlay()
{
	Super::BeginPlay();
	// Preserve the authored idle placement, then follow the animated wrist.
	if (IdlePose)
	{
		GetMesh()->PlayAnimation(IdlePose,true);
		GetMesh()->TickAnimation(0.f,false);
		GetMesh()->RefreshBoneTransforms();
		ThirdModel->AttachToComponent(GetMesh(), FAttachmentTransformRules::KeepWorldTransform, TEXT("hand_r"));
	}
	if (Locomotion)
	{
		GetMesh()->SetAnimInstanceClass(UD2Pose::StaticClass());
		if (auto* Instance = GetMesh()->GetSingleNodeInstance()) Instance->SetAnimationAsset(Locomotion, true);
	}
	ApplyKit();
}

const FD2Item* AD2Character::ActiveItem() const
{
	const auto* GI = GetGameInstance<UD2GameInstance>();
	const auto* PS = GetPlayerState<AD2PlayerState>();
	if (!GI || !GI->Catalog || !PS) return nullptr;
	return GI->Catalog->Find(bSecondary ? PS->Kit.Secondary : PS->Kit.Primary);
}

void AD2Character::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);
	ApplyKit();
}

void AD2Character::OnRep_PlayerState()
{
	Super::OnRep_PlayerState();
	ApplyKit();
}

void AD2Character::ApplyKit()
{
	const auto* Item = ActiveItem();
	if (!Item) return;
	const auto* Catalog = GetGameInstance<UD2GameInstance>()->Catalog.Get();
	const auto& Kit = GetPlayerState<AD2PlayerState>()->Kit;
	if (HasAuthority())
	{
		Reserves[0] = Catalog->Find(Kit.Primary)->Capacity;
		Reserves[1] = Catalog->Find(Kit.Secondary)->Capacity;
		CurrentAmmo = Item->Capacity;
	}
	OnRep_Slot();
}

void AD2Character::OnRep_Slot()
{
	const auto* Item = ActiveItem();
	if (!Item) return;
	StopFire();
	MaxAmmo = Item->Capacity;
	FireRate = Item->Interval;
	SwitchAt = GetWorld()->GetTimeSeconds();
	ViewModel->SetStaticMesh(Item->Model);
	ThirdModel->SetStaticMesh(Item->Model);
	UMaterialInstanceDynamic* Finish = UMaterialInstanceDynamic::Create(Item->Model->GetMaterial(0),this);
	Finish->SetVectorParameterValue(TEXT("Finish"),Dock::Color(GetPlayerState<AD2PlayerState>()->Kit.Finish));
	ViewModel->SetMaterial(0,Finish);
	ThirdModel->SetMaterial(0,Finish);
	ForceNetUpdate();
}

void AD2Character::ChoosePrimary() { if (CanAct()) ServerSlot(false); }
void AD2Character::ChooseSecondary() { if (CanAct()) ServerSlot(true); }

void AD2Character::ServerSlot_Implementation(bool bUseSecond)
{
	if (!CanAct() || !Controller || bSecondary == bUseSecond || !ActiveItem()) return;
	const double Now = GetWorld()->GetTimeSeconds();
	if (Now < SwitchAt + .25) return;
	Reserves[bSecondary ? 1 : 0] = CurrentAmmo;
	bSecondary = bUseSecond;
	CurrentAmmo = Reserves[bSecondary ? 1 : 0];
	NextPulse = FMath::Max(Now+.25, NextPulse);
	OnRep_Slot();
}

void AD2Character::PawnClientRestart()
{
	Super::PawnClientRestart();
	if (const auto* PC = Cast<APlayerController>(Controller))
	{
		if (auto* Input = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()))
		{
			Input->RemoveMappingContext(DefaultMappingContext);
			Input->AddMappingContext(DefaultMappingContext, 0);
		}
	}
}

void AD2Character::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AD2Character, Health);
	DOREPLIFETIME(AD2Character, bSecondary);
	DOREPLIFETIME_CONDITION(AD2Character, CurrentAmmo, COND_OwnerOnly);
}

bool AD2Character::CanAct() const
{
	const auto* State = GetWorld()->GetGameState<AD2GameState>();
	const auto* PC = Cast<APlayerController>(Controller);
	return Health > 0 && (!PC || !PC->IsMoveInputIgnored()) && (!State || State->CanPlay());
}

void AD2Character::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const double Now = GetWorld()->GetTimeSeconds();
	const bool Moving = GetVelocity().Size2D() > 100;
	if (Locomotion)
	{
		// The blend space has concentric square rings at walk and jog speed.
		// Use replicated velocity in the pawn's frame, including on simulated proxies.
		const FVector Local = GetActorTransform().InverseTransformVectorNoScale(GetVelocity());
		const double Speed = Local.Size2D();
		const double Peak = FMath::Max(FMath::Abs(Local.X), FMath::Abs(Local.Y));
		const double Radius = FMath::Min(Speed / FMath::Max(1.f, WalkSpeed), 1.);
		const FVector Target = Peak > 3 ? FVector(Local.X, Local.Y, 0.) * (Radius / Peak) : FVector::ZeroVector;
		Gait = FMath::VInterpTo(Gait, Target, DeltaSeconds, 14.f);
		if (auto* Instance = GetMesh()->GetSingleNodeInstance())
		{
			Instance->SetBlendSpacePosition(Gait);
			const float Rate = FMath::Clamp(float(Speed) / FMath::Max(1.f, WalkSpeed), 1.f, 1.5f);
			Instance->SetPlayRate(GetCharacterMovement()->IsFalling() ? .18f : Rate);
		}
	}
	else if (bJogging != Moving && IdlePose && JogPose)
	{
		bJogging = Moving;
		GetMesh()->PlayAnimation(Moving ? JogPose.Get() : IdlePose.Get(),true);
	}
	if (IsLocallyControlled())
	{
		const double Step = Moving ? FMath::Sin(Now*14) : .23*FMath::Sin(Now*3.5);
		const double Pulse = FMath::Max(0.,1.-(Now-PulseAt)*10.);
		const double Equip = FMath::Max(0.,1.-(Now-SwitchAt)*4.);
		const double Regen = FMath::Sin(PI*FMath::Clamp((Now-RefillAt)*2.,0.,1.));
		ViewModel->SetRelativeLocationAndRotation(FVector((bSecondary ? 53. : 64.)-2.4*Pulse,17+.65*Step,
			-13+.45*Step-19*Equip-7*Regen),FRotator(2+Pulse*3-Equip*20,-12,Regen*27));
	}
	if (!CanAct()) { StopFire(); return; }
	if (GetVelocity().Size2D() > 100 && Now >= NextStep && GetCharacterMovement()->IsMovingOnGround())
	{
		NextStep = Now + (GetVelocity().Size2D() > 650 ? .27 : .4);
		const auto* Camera = UGameplayStatics::GetPlayerCameraManager(this,0);
		if (!Camera) return;
		const float Gain = FMath::Clamp(1.0 - FVector::Distance(GetActorLocation(), Camera->GetCameraLocation()) / 1750.0, 0.0, 1.0);
		if (Gain > 0) UGameplayStatics::PlaySoundAtLocation(this, StepSound, GetActorLocation(), .48f * Gain);
	}
}

void AD2Character::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
	PlayerInputComponent->BindKey(EKeys::One,IE_Pressed,this,&AD2Character::ChoosePrimary);
	PlayerInputComponent->BindKey(EKeys::Two,IE_Pressed,this,&AD2Character::ChooseSecondary);
	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		if (JumpAction)
		{
			EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Started, this, &AD2Character::StartJump);
			EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Completed, this, &ACharacter::StopJumping);
		}
		if (MoveAction)
		{
			EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AD2Character::Move);
		}
		if (LookAction)
		{
			EnhancedInputComponent->BindAction(LookAction, ETriggerEvent::Triggered, this, &AD2Character::Look);
		}
		if (SprintAction)
		{
			EnhancedInputComponent->BindAction(SprintAction, ETriggerEvent::Started, this, &AD2Character::StartSprint);
			EnhancedInputComponent->BindAction(SprintAction, ETriggerEvent::Completed, this, &AD2Character::StopSprint);
		}
		if (CrouchAction)
		{
			EnhancedInputComponent->BindAction(CrouchAction, ETriggerEvent::Started, this, &AD2Character::StartCrouch);
			EnhancedInputComponent->BindAction(CrouchAction, ETriggerEvent::Completed, this, &AD2Character::StopCrouch);
		}
		if (FireAction)
		{
			EnhancedInputComponent->BindAction(FireAction, ETriggerEvent::Started, this, &AD2Character::StartFire);
			EnhancedInputComponent->BindAction(FireAction, ETriggerEvent::Completed, this, &AD2Character::StopFire);
			EnhancedInputComponent->BindAction(FireAction, ETriggerEvent::Canceled, this, &AD2Character::StopFire);
		}
		if (ReloadAction)
		{
			EnhancedInputComponent->BindAction(ReloadAction, ETriggerEvent::Started, this, &AD2Character::Reload);
		}
	}
}

void AD2Character::Move(const FInputActionValue& Value)
{
	if (!CanAct()) return;
	FVector2D MovementVector = Value.Get<FVector2D>();
	if (Controller != nullptr)
	{
		AddMovementInput(GetActorForwardVector(), MovementVector.Y);
		AddMovementInput(GetActorRightVector(), MovementVector.X);
	}
}

void AD2Character::Look(const FInputActionValue& Value)
{
	FVector2D LookAxisVector = Value.Get<FVector2D>();
	if (Controller != nullptr)
	{
		const auto* GI = GetGameInstance<UD2GameInstance>();
		const float Scale = GI ? GI->Sensitivity : 1.f;
		AddControllerYawInput(LookAxisVector.X * Scale);
		AddControllerPitchInput(LookAxisVector.Y * Scale);
	}
}

void AD2Character::StartJump() { if (CanAct()) Jump(); }

void AD2Character::StartSprint()
{
	if (!CanAct()) return;
	GetCharacterMovement()->MaxWalkSpeed = SprintSpeed;
	ServerSprint(true);
}

void AD2Character::StopSprint()
{
	GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;
	ServerSprint(false);
}

void AD2Character::ServerSprint_Implementation(bool bEnabled)
{
	GetCharacterMovement()->MaxWalkSpeed = bEnabled && CanAct() ? SprintSpeed : WalkSpeed;
}

void AD2Character::StartCrouch() { if (CanAct()) Crouch(); }
void AD2Character::StopCrouch() { UnCrouch(); }

void AD2Character::StartFire()
{
	if (!CanAct() || CurrentAmmo == 0) return;
	FireShot();
	GetWorldTimerManager().SetTimer(FireTimerHandle, this, &AD2Character::FireShot, FireRate, true);
}

void AD2Character::StopFire()
{
	GetWorldTimerManager().ClearTimer(FireTimerHandle);
}

void AD2Character::FireShot()
{
	if (CanAct() && CurrentAmmo > 0) ServerTag();
	else StopFire();
}

void AD2Character::ServerTag_Implementation()
{
	const double Now = GetWorld()->GetTimeSeconds();
	const auto* Item = ActiveItem();
	if (!Item || !CanAct() || !Controller || CurrentAmmo <= 0 || Now < NextPulse) return;
	NextPulse = Now + FireRate * .9;
	--CurrentAmmo;
	MulticastPulse();
	auto* Mode = GetWorld()->GetAuthGameMode<AD2GameMode>();
	const FVector Eye = FirstPersonCameraComponent->GetComponentLocation();
	FHitResult Hit;
	const FVector Direction = FMath::VRandCone(GetControlRotation().Vector(),FMath::DegreesToRadians(Item->Spread));
	if (GetWorld()->LineTraceSingleByChannel(Hit, Eye, Eye + Direction*10000,
		ECC_Visibility, FCollisionQueryParams(SCENE_QUERY_STAT(DuelTag), false, this)))
	{
		if (Mode) Mode->RegisterTag(this, Hit.GetActor());
	}
}

void AD2Character::MulticastPulse_Implementation()
{
	PulseAt = GetWorld()->GetTimeSeconds();
	UGameplayStatics::PlaySoundAtLocation(this, PulseSound, GetActorLocation(), IsLocallyControlled() ? .45f : .22f);
}

void AD2Character::ClientConfirm_Implementation()
{
	ConfirmUntil = GetWorld()->GetTimeSeconds() + .17;
	UGameplayStatics::PlaySound2D(this, ConfirmSound);
}

void AD2Character::Freeze()
{
	StopFire();
	GetCharacterMovement()->DisableMovement();
	SetActorEnableCollision(false);
	SetActorHiddenInGame(true);
}

void AD2Character::Reload()
{
	if (!CanAct() || CurrentAmmo >= MaxAmmo) return;
	RefillAt = GetWorld()->GetTimeSeconds();
	ServerRefill();
}

void AD2Character::ServerRefill_Implementation()
{
	if (CanAct() && CurrentAmmo < MaxAmmo)
	{
		CurrentAmmo = MaxAmmo;
		NextPulse = FMath::Max(NextPulse, GetWorld()->GetTimeSeconds()+.5);
	}
}
