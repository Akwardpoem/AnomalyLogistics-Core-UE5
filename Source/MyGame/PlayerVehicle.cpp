#include "PlayerVehicle.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "ChaosWheeledVehicleMovementComponent.h"
#include "GameFramework/PlayerController.h" 

APlayerVehicle::APlayerVehicle()
{
	// Отключаем тики актора для оптимизации
	PrimaryActorTick.bCanEverTick = true;

	// Включение автоактивации физики в конструкторе
	if (GetVehicleMovement())
	{
		GetVehicleMovement()->bAutoActivate = true;
	}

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

	// Безопасный захват компонента в BeginPlay
	ChaosVehicleMovement = Cast<UChaosWheeledVehicleMovementComponent>(GetVehicleMovementComponent());

	if (!ChaosVehicleMovement)
	{
		UE_LOG(LogTemp, Error, TEXT("CRITICAL ERROR: ChaosWheeledVehicleMovementComponent not found on APlayerVehicle!"));
	}
	if (ChaosVehicleMovement)
	{
		DefaultCOMOffset = ChaosVehicleMovement->CenterOfMassOverride;
	}
	// Инициализация подсистемы ввода
	if (APlayerController* PlayerController = Cast<APlayerController>(GetController()))
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PlayerController->GetLocalPlayer()))
		{
			Subsystem->AddMappingContext(MappingContext, 0);
		}
	}

	if (CargoStrapComponent) 
	{
		CargoStrapComponent->OnStrapSnapped.AddDynamic(this, &APlayerVehicle::ForwardStrapSnapped);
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
		// Передаем оси вращения в базовый контроллер пешки
		AddControllerYawInput(LookAxisVector.X);
		AddControllerPitchInput(LookAxisVector.Y);
	}
}

void APlayerVehicle::SetEMPState(bool bIsAffected)
{
	bIsInEMPZone = bIsAffected;

	if (bIsAffected && ChaosVehicleMovement)
	{
		ChaosVehicleMovement->SetThrottleInput(0.0f);

		//ChaosVehicleMovement->TransmissionSetup.bUseAutomaticGears = false;
		ChaosVehicleMovement->SetUseAutomaticGears(false);
		//ChaosVehicleMovement->SetUseAutomaticGearbox(false);

		ChaosVehicleMovement->SetTargetGear(0, true);
	}
	else if (!bIsAffected && ChaosVehicleMovement) {
		ChaosVehicleMovement->SetUseAutomaticGears(true);
		//ChaosVehicleMovement->TransmissionSetup.bUseAutomaticGears = true;
		//ChaosVehicleMovement->SetTargetGear(1, false);
	}
}


void APlayerVehicle::RecalculateCargoPhysics() 
{
	if (!ChaosVehicleMovement || !GetMesh()) return;

	float VehicleBaseMass = GetMesh()->GetMass();
	float TotalMass = VehicleBaseMass;

	// Базовый центр масс
	FVector WeightedCOM = DefaultCOMOffset * VehicleBaseMass;

	// Все обьекты, которые соприкасаются с кузовом
	TArray<UPrimitiveComponent*> OverlappingComponents;

	GetMesh()->GetOverlappingComponents(OverlappingComponents);

	for (UPrimitiveComponent* OverlappedComp : OverlappingComponents)
	{
		// Проверяем, если не колесо
		if (OverlappedComp && OverlappedComp->IsSimulatingPhysics() && OverlappedComp != GetMesh())
		{
			AActor* OwnerActor = OverlappedComp->GetOwner();

			// Исключаем компоненты автомобиля
			if (OwnerActor && OwnerActor != this)
			{
				float CargoMass = OverlappedComp->GetMass();
				TotalMass += CargoMass;

				// Переводим позицию коробки в локальную систему автомобиля
				FVector LocalCargoPos = GetActorTransform().InverseTransformPosition(OverlappedComp->GetComponentLocation());

				//Влияние веса и положения коробки
				WeightedCOM += LocalCargoPos * CargoMass;
			}
		}
	}
	if (TotalMass > 0.0f) 
	{
		FVector COMOffset = WeightedCOM / TotalMass;

		// Меняем центр масс строго через нативный компонент Chaos! 
		// Это исключает физические взрывы и заставляет подвеску честно проседать под весом ящиков
		ChaosVehicleMovement->bEnableCenterOfMassOverride = true;
		ChaosVehicleMovement->CenterOfMassOverride = COMOffset;
	}
}

bool APlayerVehicle::RequestStrapBetweenSockets(UPrimitiveComponent* CompA, UPrimitiveComponent* CompB, float BreakForce)
{
	if (CargoStrapComponent) {
		if (GEngine) GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Red, TEXT("Вызывается Функция создания троса"));
		return CargoStrapComponent->CreateStrap(CompA, CompB, BreakForce);
	}
	return false;
}

void APlayerVehicle::ForwardStrapSnapped(FName SocketName)
{
	OnVehicleCableSnapped.Broadcast(SocketName);
}
/*
* Старая функция крепления троса, оставить на всяк случай
void APlayerVehicle::AttachCargoWithBreakingCable(UPrimitiveComponent* CargoMesh, FName VehicleSocketName, FVector CargoLocalClickLocation, float CableBreakForce) {
	if (!CargoMesh || !GetMesh()) return;

	UPhysicsConstraintComponent* NewConstraint = NewObject<UPhysicsConstraintComponent>(this);

	if (!NewConstraint) return;
	
	NewConstraint->RegisterComponent();

	// Фиксируем кабель на держателе
	NewConstraint->AttachToComponent(GetMesh(), FAttachmentTransformRules::SnapToTargetNotIncludingScale, VehicleSocketName);

    // Физика троса
	NewConstraint->ConstraintInstance.SetLinearXLimit(ELinearConstraintMotion::LCM_Limited, 150.0f);
	NewConstraint->ConstraintInstance.SetLinearYLimit(ELinearConstraintMotion::LCM_Limited, 150.0f);
	NewConstraint->ConstraintInstance.SetLinearZLimit(ELinearConstraintMotion::LCM_Limited, 150.0f);

	// Параметры троса
	NewConstraint->ConstraintInstance.ProfileInstance.LinearLimit.bSoftConstraint = true;
	NewConstraint->ConstraintInstance.ProfileInstance.LinearLimit.Stiffness = 80.0f; // Упругость
	NewConstraint->ConstraintInstance.ProfileInstance.LinearLimit.Damping = 6.0f; // Гашение колебаний

	// Позволяем коробке свободно вращаться вдоль точки зацепа
	NewConstraint->ConstraintInstance.SetAngularSwing1Limit(EAngularConstraintMotion::ACM_Free, 0.0f);
	NewConstraint->ConstraintInstance.SetAngularSwing2Limit(EAngularConstraintMotion::ACM_Free, 0.0f);
	NewConstraint->ConstraintInstance.SetAngularTwistLimit(EAngularConstraintMotion::ACM_Free, 0.0f);

	// Предел прочности
	NewConstraint->SetLinearBreakable(true, CableBreakForce);

	// Связываем компоненты
	NewConstraint->SetConstrainedComponents(GetMesh(), NAME_None, CargoMesh, NAME_None);

	NewConstraint->ConstraintInstance.SetRefFrame(EConstraintFrame::Frame2, FTransform(CargoLocalClickLocation));

	NewConstraint->OnConstraintBroken.AddDynamic(this, &APlayerVehicle::OnCableBroken);

	NewConstraint->ComponentTags.Add(VehicleSocketName);
}
*/