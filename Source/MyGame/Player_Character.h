// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "InputActionValue.h"
#include "Player_Character.generated.h"

class UPhysicsHandleComponent;
class UInputMappingContext;
class UInputAction;
class UCameraComponent;
class USceneComponent;

UCLASS()
class MYGAME_API APlayer_Character : public ACharacter
{
	GENERATED_BODY()

public:
	// Sets default values for this character's properties
	APlayer_Character();

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

	// Called to bind functionality to input
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	UCameraComponent* FirstPersonCamera;

	// Handle cargo in hands
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Interaction")
	UPhysicsHandleComponent* PhysicsHandle;

	// Player input actions
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input")
	UInputMappingContext* MappingContext;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input")
	UInputAction* MoveAction;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input")
	UInputAction* LookAction;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input")
	UInputAction* InteractAction;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input")
	UInputAction* JumpAction;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input")
	UInputAction* CableAction;

	// Mass of holded cargo
	UPROPERTY(BlueprintReadOnly, Category = "Cargo")
	float DefaultCargoMass;

	// Release holded cargo
	UFUNCTION(BlueprintCallable, Category = "Box")
	void ReleaseCargo();

	

private:
	void Move(const FInputActionValue& Value);
	void Look(const FInputActionValue& Value);

	// Interact with cargo
	void HandleInteraction();

	// Interact with hooks on the vehicle
	void HandleCableStrap();

	// Is player holds cargo
	bool bIsHoldingCargo = false;

	float MaxInteractDistance = 250.0f;

	bool bIsWaitingForHook = false;

	// Vehicle hook(comp) A
	UPROPERTY()
	UPrimitiveComponent* PendingVehicleComponentA = nullptr;

	// Vehicle which contained hook A
	UPROPERTY()
	AActor* PendingVehicle;
};