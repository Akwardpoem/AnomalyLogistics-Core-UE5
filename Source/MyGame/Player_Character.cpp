// Fill out your copyright notice in the Description page of Project Settings.


#include "Player_Character.h"
#include "PhysicsEngine/PhysicsHandleComponent.h"
#include "Components/CapsuleComponent.h"
#include "Camera/CameraComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/PlayerController.h"
#include "VehicleStrapInterface.h"
#include "Components/PrimitiveComponent.h"

// Sets default values
APlayer_Character::APlayer_Character()
{
 	// Set this character to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

	// Initialise camera
	FirstPersonCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FirstPersonCamera"));
	if (FirstPersonCamera && RootComponent){
		FirstPersonCamera->SetupAttachment(RootComponent);

		FirstPersonCamera->SetRelativeLocation(FVector(0.0f, 0.0f, 60.0f));
		FirstPersonCamera->bUsePawnControlRotation = true;
	}

	bUseControllerRotationYaw = true;

	// Create holding component
	PhysicsHandle = CreateDefaultSubobject<UPhysicsHandleComponent>(TEXT("PhysicsHandle"));

}

// Called when the game starts or when spawned
void APlayer_Character::BeginPlay()
{
	Super::BeginPlay();

	// Connect input mapping
	if (APlayerController* PlayerController = Cast<APlayerController>(Controller))
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PlayerController->GetLocalPlayer()))
		{
			if (MappingContext)
			{
				Subsystem->AddMappingContext(MappingContext, 0);
			}
		}
	}
}

// Called every frame
void APlayer_Character::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
}

// Called to bind functionality to input
void APlayer_Character::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		EnhancedInputComponent->BindAction(InteractAction, ETriggerEvent::Started, this, &APlayer_Character::HandleInteraction);
		EnhancedInputComponent->BindAction(CableAction, ETriggerEvent::Started, this, &APlayer_Character::HandleCableStrap);

		EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &APlayer_Character::Move);
		EnhancedInputComponent->BindAction(LookAction, ETriggerEvent::Triggered, this, &APlayer_Character::Look);

		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Started, this, &ACharacter::Jump);
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Completed, this, &ACharacter::StopJumping);
	}
}

void APlayer_Character::Move(const FInputActionValue& Value) {
	FVector2D MovementVector = Value.Get<FVector2D>();

	if (Controller != nullptr) {

		AddMovementInput(GetActorForwardVector(), MovementVector.Y);
		AddMovementInput(GetActorRightVector(), MovementVector.X);
	}
}

void APlayer_Character::Look(const FInputActionValue& Value) {
	FVector2D LookAxisVector = Value.Get<FVector2D>();

	if (Controller != nullptr) {

		AddControllerYawInput(LookAxisVector.X);
		AddControllerPitchInput(LookAxisVector.Y);
	}
}

void APlayer_Character::HandleInteraction()
{
	// If holding
	if (bIsHoldingCargo) {
		ReleaseCargo();
		return;
	}

	// Search for a cargo
	FVector Start = FirstPersonCamera->GetComponentLocation();

	FVector End = Start + (FirstPersonCamera->GetForwardVector() * MaxInteractDistance);

	FHitResult HitResult;
	FCollisionQueryParams Params;
	Params.AddIgnoredActor(this);

	if (GetWorld()->LineTraceSingleByChannel(HitResult, Start, End, ECC_Visibility, Params))
	{
		UPrimitiveComponent* HitComp = HitResult.GetComponent();

		// If find cargo and player can handle it
		if (HitComp && HitComp->IsSimulatingPhysics() && HitComp != GetMesh() && HitComp->GetMass() <= 100.0f) {

			AActor* OwnerActor = HitComp->GetOwner();

			if (OwnerActor && OwnerActor != this) {

				bIsHoldingCargo = true;

				// Player ignores cargo collision when holding it
				if (GetCapsuleComponent())
				{
					HitComp->IgnoreComponentWhenMoving(GetCapsuleComponent(), true);
					GetCapsuleComponent()->IgnoreComponentWhenMoving(HitComp, true);
				} 
				
				// Grab cargo
				DefaultCargoMass = HitComp->GetMass();
				PhysicsHandle->GrabComponentAtLocationWithRotation(HitComp, NAME_None, HitComp->GetComponentLocation(), HitComp->GetComponentRotation());
				PhysicsHandle->SetLinearStiffness(100);
				HitComp->WakeRigidBody();

			}
		}
	}
}

void APlayer_Character::ReleaseCargo()
{
	if (PhysicsHandle) {

		if (UPrimitiveComponent* GrabbedComp = PhysicsHandle->GetGrabbedComponent())
		{
			// Back cargo parameters
			if (GetCapsuleComponent())
			{
				GrabbedComp->IgnoreComponentWhenMoving(GetCapsuleComponent(), false);
				GetCapsuleComponent()->IgnoreComponentWhenMoving(GrabbedComp, false);
			}
			GrabbedComp->SetMassOverrideInKg(NAME_None, DefaultCargoMass);
		}

		PhysicsHandle->ReleaseComponent();
	}
	bIsHoldingCargo = false;
}

void APlayer_Character::HandleCableStrap()
{
	// Find hook in point of player view
	FVector Start = FirstPersonCamera->GetComponentLocation();

	FVector End = Start + (FirstPersonCamera->GetForwardVector() * MaxInteractDistance);

	FHitResult HitResult;
	FCollisionQueryParams Params;
	Params.AddIgnoredActor(this);
	if (GetAttachParentActor()) Params.AddIgnoredActor(GetAttachParentActor());
	
	if (GetWorld()->LineTraceSingleByChannel(HitResult, Start, End, ECC_Visibility, Params)) 
	{
		// If find hook
		UPrimitiveComponent* HitComp = HitResult.GetComponent();
		AActor* HitActor = HitResult.GetActor();
		if (!HitComp || !HitActor) return;

		if (HitActor->GetClass()->ImplementsInterface(UVehicleStrapInterface::StaticClass())) {

			if (HitComp->GetFName().ToString().Contains(TEXT("SocketHook")))
			{
				// First player pending hook
				if (!bIsWaitingForHook)
				{
					bIsWaitingForHook = true;
					PendingVehicleComponentA = HitComp;
					PendingVehicle = HitActor;

				}
				// Second pending hook
				else
				{
					if (HitComp != PendingVehicleComponentA && HitActor == PendingVehicle)
					{
						IVehicleStrapInterface* StrapInterface = Cast<IVehicleStrapInterface>(PendingVehicle);

						// Request create strap between hook A and hook B
						if (StrapInterface) {
							StrapInterface->RequestStrapBetweenHooks(PendingVehicleComponentA, HitComp, 1000000.0f);
						}
					}

					// Back player to waiting for hook A
					bIsWaitingForHook = false;
					PendingVehicleComponentA = nullptr;
					PendingVehicle = nullptr;
				}
			}
		}
	}
}

