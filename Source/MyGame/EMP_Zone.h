// Fill out your copyright notice in the Description page of Project Settings.
// EMP anomaly
// Turns off engine on vehicle

#pragma once

#include "CoreMinimal.h"
#include "Anomaly_Base.h"
#include "EMP_Zone.generated.h"


UCLASS()
class MYGAME_API AEMP_Zone : public AAnomaly_Base
{
	GENERATED_BODY()
	
public:
	AEMP_Zone();

protected:

	// Called when player enters trigger zone
	virtual void OnAnomalyZoneEntered(AActor* ActivatedBy) override;

	// Called when player exits trigger zone
	virtual void OnAnomalyZoneExited(AActor* ActivatedBy) override;

};

