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

	// Инициализация камеры
	FirstPersonCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FirstPersonCamera"));
	if (FirstPersonCamera && RootComponent){
		FirstPersonCamera->SetupAttachment(RootComponent);

		FirstPersonCamera->SetRelativeLocation(FVector(0.0f, 0.0f, 60.0f));
		FirstPersonCamera->bUsePawnControlRotation = true;
	}

	bUseControllerRotationYaw = true;

	PhysicsHandle = CreateDefaultSubobject<UPhysicsHandleComponent>(TEXT("PhysicsHandle"));

	// Создаем точку, к которой будет прикреплен ящик в руках
	//HoldLocation = CreateDefaultSubobject<USceneComponent>(TEXT("HoldLocation"));
	//HoldLocation->SetupAttachment(FirstPersonCamera);
	//HoldLocation->SetRelativeLocation(FVector(100.0f, 400.0f, -100.0f)); // Метр перед грудью (как носит обычный человек)
}

// Called when the game starts or when spawned
void APlayer_Character::BeginPlay()
{
	Super::BeginPlay();

	// Подключаем Input Mapping Context для локального игрока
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

		// Привязка движения
		EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &APlayer_Character::Move);
		EnhancedInputComponent->BindAction(LookAction, ETriggerEvent::Triggered, this, &APlayer_Character::Look);

		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Started, this, &ACharacter::Jump);
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Completed, this, &ACharacter::StopJumping);
	}
}

// Управление удерживанием
void APlayer_Character::HandleInteraction()
{
	// Если что-то есть, отпускаем
	if (bIsHoldingCargo) {
		ReleaseCargo();
		return;
	}

	// Стреляем лучом из глаз персонажа вперед, чтобы найти коробку
	FVector Start = FirstPersonCamera->GetComponentLocation();

	FVector End = Start + (FirstPersonCamera->GetForwardVector() * MaxInteractDistance);

	FHitResult HitResult;
	FCollisionQueryParams Params;
	Params.AddIgnoredActor(this);

	if (GetWorld()->LineTraceSingleByChannel(HitResult, Start, End, ECC_Visibility, Params))
	{
		UPrimitiveComponent* HitComp = HitResult.GetComponent();

		// Сможет ли игрок поднять предмет
		if (HitComp && HitComp->IsSimulatingPhysics() && HitComp != GetMesh() && HitComp->GetMass() <= 100.0f) {

			AActor* OwnerActor = HitComp->GetOwner();

			if (OwnerActor && OwnerActor != this) {

				bIsHoldingCargo = true;

				if (GetCapsuleComponent()) //
				{
					HitComp->IgnoreComponentWhenMoving(GetCapsuleComponent(), true);
					GetCapsuleComponent()->IgnoreComponentWhenMoving(HitComp, true);
				}  //
				
				DefaultCargoMass = HitComp->GetMass();
				// Хватаем предмет
				PhysicsHandle->GrabComponentAtLocationWithRotation(HitComp, NAME_None, HitComp->GetComponentLocation(), HitComp->GetComponentRotation());
				PhysicsHandle->SetLinearStiffness(100);
				HitComp->WakeRigidBody();

			}
		}
	}
}

// Отпустить предмет
void APlayer_Character::ReleaseCargo()
{
	if (PhysicsHandle) {

		// Находим меш предмета, который мы держим прямо сейчас, до того как отпустить его
		if (UPrimitiveComponent* GrabbedComp = PhysicsHandle->GetGrabbedComponent())
		{
			// Возвращаем физическое столкновение с ногами игрока обратно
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
	FVector Start = FirstPersonCamera->GetComponentLocation();

	FVector End = Start + (FirstPersonCamera->GetForwardVector() * MaxInteractDistance);

	FHitResult HitResult;
	FCollisionQueryParams Params;
	Params.AddIgnoredActor(this);
	if (GetAttachParentActor()) Params.AddIgnoredActor(GetAttachParentActor());
	
	if (GetWorld()->LineTraceSingleByChannel(HitResult, Start, End, ECC_Visibility, Params)) {
		UPrimitiveComponent* HitComp = HitResult.GetComponent();
		AActor* HitActor = HitResult.GetActor();
		if (!HitComp || !HitActor) return;

		if (HitActor->GetClass()->ImplementsInterface(UVehicleStrapInterface::StaticClass())) {

			if (HitComp->GetFName().ToString().Contains(TEXT("SocketHook")))
			{
				if (!bIsWaitingForCargoHook)
				{
					bIsWaitingForCargoHook = true;
					PendingVehicleComponentA = HitComp;
					PendingVehicleActor = HitActor;

					if (GEngine) {
						GEngine->AddOnScreenDebugMessage(-1, 4.f, FColor::Green, TEXT("Выбран сокет 1"));
					}
				}
				else
				{
					if (HitComp != PendingVehicleComponentA)
					{
						IVehicleStrapInterface* StrapInterface = Cast<IVehicleStrapInterface>(PendingVehicleActor);
						if (GEngine) {
							GEngine->AddOnScreenDebugMessage(-1, 4.f, FColor::Orange, TEXT("Выбран сокет 2"));
						}

						if (StrapInterface) {
							StrapInterface->RequestStrapBetweenSockets(PendingVehicleComponentA, HitComp, 1000000.0f);
						}
					}
					bIsWaitingForCargoHook = false;
					PendingVehicleComponentA = nullptr;
					PendingVehicleActor = nullptr;
				}
			}

			
		}
	}
}

// Движение
void APlayer_Character::Move(const FInputActionValue& Value) {
	FVector2D MovementVector = Value.Get<FVector2D>();

	if (Controller != nullptr) {

		AddMovementInput(GetActorForwardVector(), MovementVector.Y);
		AddMovementInput(GetActorRightVector(), MovementVector.X);
	}
}

// Вращение камерой
void APlayer_Character::Look(const FInputActionValue& Value) {
	FVector2D LookAxisVector = Value.Get<FVector2D>();

	if (Controller != nullptr) {

		AddControllerYawInput(LookAxisVector.X);
		AddControllerPitchInput(LookAxisVector.Y);
	}
}