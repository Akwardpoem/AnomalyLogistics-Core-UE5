#pragma once

#include "CoreMinimal.h"
#include "WheeledVehiclePawn.h"
#include "InputActionValue.h"
#include "EMP_Affectable.h"
#include "VehicleStrapInterface.h"
#include "VehicleCargoStrapComponent.h"
#include "PlayerVehicle.generated.h"

class UChaosWheeledVehicleMovementComponent;
class UInputMappingContext;
class UInputAction;

UCLASS()
class MYGAME_API APlayerVehicle : public AWheeledVehiclePawn, public IEMP_Affectable, public IVehicleStrapInterface
{
	GENERATED_BODY()

public:
	APlayerVehicle();

protected:
	virtual void BeginPlay() override;

	// Cable component
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Vehicle | Cargo")
	UVehicleCargoStrapComponent* CargoStrapComponent;

public:
	void Tick(float DeltaTime) override;

	// Setup player input when enter the vehicle
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

	// Request cable create function
	virtual bool RequestStrapBetweenHooks(UPrimitiveComponent* CompA, UPrimitiveComponent* CompB, float BreakForce) override;

	// Vehicle input actions

	UPROPERTY(BlueprintReadWrite, Category = "Vehicle | Movement")
	UChaosWheeledVehicleMovementComponent* ChaosVehicleMovement;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Vehicle | Input")
	UInputMappingContext* MappingContext;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Vehicle | Input")
	UInputAction* ThrottleAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Vehicle | Input")
	UInputAction* SteerAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Vehicle | Input")
	UInputAction* LookAction;

	// Is Vehicle in EMP anomaly
	UPROPERTY(BlueprintReadOnly, Category = "Vehicle | State")
	bool bIsInEMPZone = false;

	// EMP state function
	virtual void SetEMPState(bool bIsAffected) override;

	// Connects blueprint nodes with c++ code
	UPROPERTY(BlueprintAssignable, Category= "Vehicle | Event" )
	FOnStrapSnapped OnVehicleStrapSnapped;


private:

	// Called when a cable snaps
	UFUNCTION()
	void StrapSnapped(FName SocketName);
	
	// Input functions
	void ApplyThrottle(const FInputActionValue& Value);
	void Turn(const FInputActionValue& Value);
	void Look(const FInputActionValue& Value);

	// Dynamic recalculation center of mass
	void RecalculateCargoPhysics();

	// Empty car center of mass
	FVector DefaultCOMOffset;

	// Set of cargo currentl held by vehicle
	TSet<UPrimitiveComponent*> HeldCargo;
};
