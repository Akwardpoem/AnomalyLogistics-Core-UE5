// Fill out your copyright notice in the Description page of Project Settings.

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

	virtual void OnAnomalyZoneEntered(AActor* ActivatedBy) override;
	virtual void OnAnomalyZoneExited(AActor* ActivatedBy) override;

};

