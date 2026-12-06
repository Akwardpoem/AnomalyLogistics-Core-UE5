#pragma once

#include "CoreMinimal.h"
#include "WheeledVehiclePawn.h"
#include "InputActionValue.h"
#include "EMP_Affectable.h"
#include "VehicleStrapInterface.h"
#include "VehicleCargoStrapComponent.h"
#include "PlayerVehicle.generated.h" // ЭТОТ ИНКЛУД ВСЕГДА ДОЛЖЕН БЫТЬ ПОСЛЕДНИМ!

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

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Vehicle | Cargo")
	UVehicleCargoStrapComponent* CargoStrapComponent;

public:
	void Tick(float DeltaTime) override;

	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

	virtual bool RequestStrapBetweenSockets(UPrimitiveComponent* CompA, UPrimitiveComponent* CompB, float BreakForce) override;


	/** Ссылка на компонент движения Chaos Vehicle */
	UPROPERTY(BlueprintReadWrite, Category = "Vehicle | Movement")
	UChaosWheeledVehicleMovementComponent* ChaosVehicleMovement;

	/** Enhanced Input: Контекст маппинга */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Vehicle | Input")
	UInputMappingContext* MappingContext;

	/** Enhanced Input: Действия */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Vehicle | Input")
	UInputAction* ThrottleAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Vehicle | Input")
	UInputAction* SteerAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Vehicle | Input")
	UInputAction* LookAction;

	UPROPERTY(BlueprintReadOnly, Category = "Vehicle | State")
	bool bIsInEMPZone = false;

	virtual void SetEMPState(bool bIsAffected) override;

	/** Функция для стягивания тросов на кузове */
	UPROPERTY(BlueprintAssignable, Category= "Vehicle | Event" )
	FOnStrapSnapped OnVehicleCableSnapped;


private:
	UFUNCTION()
	void ForwardStrapSnapped(FName SocketName);

	void ApplyThrottle(const FInputActionValue& Value);
	void Turn(const FInputActionValue& Value);
	void Look(const FInputActionValue& Value);

	// Динамический пересчет веса и центра тяжести
	void RecalculateCargoPhysics();

	// Центр масс пустого автомобиля

	FVector DefaultCOMOffset;
};
