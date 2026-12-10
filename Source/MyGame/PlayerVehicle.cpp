#include "PlayerVehicle.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "ChaosWheeledVehicleMovementComponent.h"
#include "GameFramework/PlayerController.h" 

APlayerVehicle::APlayerVehicle()
{
	PrimaryActorTick.bCanEverTick = true;

	if (GetVehicleMovement())
	{
		GetVehicleMovement()->bAutoActivate = true;
	}

	// Create strap
	CargoStrapComponent = CreateDefaultSubobject<UVehicleCargoStrapComponent>(TEXT("CargoStrapComponent"));
}

void APlayerVehicle::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	RecalculateCargoPhysics();
}

void APlayerVehicle::BeginPlay()
{
	Super::BeginPlay();

	// Initialise vehicle
	ChaosVehicleMovement = Cast<UChaosWheeledVehicleMovementComponent>(GetVehicleMovementComponent());

	if (!ChaosVehicleMovement)
	{
		UE_LOG(LogTemp, Error, TEXT("CRITICAL ERROR: ChaosWheeledVehicleMovementComponent not found on APlayerVehicle!"));
	}

	if (ChaosVehicleMovement)
	{
		// Default center of mass
		DefaultCOMOffset = ChaosVehicleMovement->CenterOfMassOverride;
	}

	// Initialise input system
	if (APlayerController* PlayerController = Cast<APlayerController>(GetController()))
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PlayerController->GetLocalPlayer()))
		{
			Subsystem->AddMappingContext(MappingContext, 0);
		}
	}

	if (CargoStrapComponent) 
	{
		// Set cable break function
		CargoStrapComponent->OnStrapSnapped.AddDynamic(this, &APlayerVehicle::StrapSnapped);
	}
}

void APlayerVehicle::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		EnhancedInputComponent->BindAction(ThrottleAction, ETriggerEvent::Triggered, this, &APlayerVehicle::ApplyThrottle);
		EnhancedInputComponent->BindAction(ThrottleAction, ETriggerEvent::Completed, this, &APlayerVehicle::ApplyThrottle);

		EnhancedInputComponent->BindAction(SteerAction, ETriggerEvent::Triggered, this, &APlayerVehicle::Turn);
		EnhancedInputComponent->BindAction(SteerAction, ETriggerEvent::Completed, this, &APlayerVehicle::Turn);

		EnhancedInputComponent->BindAction(LookAction, ETriggerEvent::Triggered, this, &APlayerVehicle::Look);
	}
}

void APlayerVehicle::ApplyThrottle(const FInputActionValue& Value)
{
	if (ChaosVehicleMovement)
	{
		float ThrottleValue = Value.Get<float>();
		if (!bIsInEMPZone) {
			if (ThrottleValue > 0.0f) {

				ChaosVehicleMovement->SetThrottleInput(ThrottleValue);
				ChaosVehicleMovement->SetBrakeInput(0.0f);
			}
			else {

				ChaosVehicleMovement->SetThrottleInput(0.0f);
				ChaosVehicleMovement->SetBrakeInput(-ThrottleValue);
			}
		}
	}
}

void APlayerVehicle::Turn(const FInputActionValue& Value)
{
	if (ChaosVehicleMovement)
	{
		ChaosVehicleMovement->SetSteeringInput(Value.Get<float>());
	}
}

void APlayerVehicle::Look(const FInputActionValue& Value)
{
	FVector2D LookAxisVector = Value.Get<FVector2D>();

	if (Controller)
	{
		AddControllerYawInput(LookAxisVector.X);
		AddControllerPitchInput(LookAxisVector.Y);
	}
}

void APlayerVehicle::SetEMPState(bool bIsAffected)
{
	bIsInEMPZone = bIsAffected;

	if (bIsAffected && ChaosVehicleMovement)
	{
		// Turn off engine
		ChaosVehicleMovement->SetThrottleInput(0.0f);
		ChaosVehicleMovement->SetUseAutomaticGears(false);
		ChaosVehicleMovement->SetTargetGear(0, true);
	}
	else if (!bIsAffected && ChaosVehicleMovement) 
	{
		// Turn on engine
		ChaosVehicleMovement->SetUseAutomaticGears(true);
	}
}


void APlayerVehicle::RecalculateCargoPhysics() 
{
	if (!ChaosVehicleMovement || !GetMesh() || !CargoStrapComponent) return;

	float VehicleBaseMass = ChaosVehicleMovement->Mass;
	float TotalMass = VehicleBaseMass;

	// Weighted center of empty vehicle mass
	FVector WeightedCOM = DefaultCOMOffset * VehicleBaseMass;

	// Get all cargo held by straps
	CargoStrapComponent->GetAllHeldCargo(HeldCargo);

	for (UPrimitiveComponent* OverlappedComp : HeldCargo)
	{
		if (OverlappedComp && OverlappedComp->IsSimulatingPhysics() && OverlappedComp != GetMesh())
		{
			AActor* OwnerActor = OverlappedComp->GetOwner();

			if (OwnerActor && OwnerActor != this)
			{
				float CargoMass = OverlappedComp->GetMass();
				TotalMass += CargoMass;

				FVector LocalCargoPos = GetActorTransform().InverseTransformPosition(OverlappedComp->GetComponentLocation());

				// Add influence of cargo
				WeightedCOM += LocalCargoPos * CargoMass;
			}
		}
	}
	if (TotalMass > 0.0f) 
	{
		// Change center of vehicle mass if it held cargo
		FVector COMOffset = WeightedCOM / TotalMass;

		ChaosVehicleMovement->bEnableCenterOfMassOverride = true;
		ChaosVehicleMovement->CenterOfMassOverride = COMOffset;
	}
}

bool APlayerVehicle::RequestStrapBetweenHooks(UPrimitiveComponent* CompA, UPrimitiveComponent* CompB, float BreakForce)
{
	if (CargoStrapComponent) {
		return CargoStrapComponent->CreateStrap(CompA, CompB, BreakForce);
	}
	return false;
}

void APlayerVehicle::StrapSnapped(FName SocketName)
{
	OnVehicleStrapSnapped.Broadcast(SocketName);
}
