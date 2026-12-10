// Fill out your copyright notice in the Description page of Project Settings.
// Gravity anomaly code

#pragma once

#include "CoreMinimal.h"
#include "Anomaly_Base.h"
#include "PhysicsEngine/RadialForceComponent.h"
#include "Gravity_Zone.generated.h"

UCLASS()
class MYGAME_API AGravity_Zone : public AAnomaly_Base
{
	GENERATED_BODY()
	

public:

	AGravity_Zone();

protected:
	virtual void BeginPlay() override;

	virtual void Tick(float DeltaTime) override;

	// Gravity Sphere component
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Anomaly | Physics")
	URadialForceComponent* GravityForce;

	// Zone enter function
	virtual void OnAnomalyZoneEntered(AActor* ActivatedBy) override;

	// Anomaly discharge timer
	FTimerHandle DischargeTimerHandle;
	// Anomaly recharge timer
	FTimerHandle RechargeTimerHandle;

	// Called when anomaly discharges
	void TriggerDischarge();

	// Called when anomaly resets
	void ResetAnomaly();

	// Is player triggered anomaly
	bool bIsTriggered = false;

	// Is anomaly not discharged (apply force)
	bool bIsPulling = false;

	// Save every object in trigger zone
	UFUNCTION()
	void OnVortexBeginOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	// Delete object from captured when leaving trigger zone 
	UFUNCTION()
	void OnVortexEndOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);

private:
	// Objects in anomaly influence zone
	TArray<TWeakObjectPtr<UPrimitiveComponent>> CapturedComponents;
};

