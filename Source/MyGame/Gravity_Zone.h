// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Anomaly_Base.h"
#include "PhysicsEngine/RadialForceComponent.h"
#include "Gravity_Zone.generated.h"

/**
 * 
 */
UCLASS()
class MYGAME_API AGravity_Zone : public AAnomaly_Base
{
	GENERATED_BODY()
	

public:

	AGravity_Zone();

protected:
	virtual void BeginPlay() override;

	virtual void Tick(float DeltaTime) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Anomaly | Physics")
	URadialForceComponent* GravityForce;

	virtual void OnAnomalyZoneEntered(AActor* ActivatedBy) override;

	FTimerHandle DischargeTimerHandle;
	FTimerHandle RechargeTimerHandle;

	void TriggerDischarge();

	void ResetAnomaly();

	bool bIsTriggered;

	UFUNCTION()
	void OnVortexBeginOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherbodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION()
	void OnVortexEndOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);

private:
	TArray<TWeakObjectPtr<UPrimitiveComponent>> CapturedComponents;
};

