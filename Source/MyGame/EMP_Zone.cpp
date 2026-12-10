// Fill out your copyright notice in the Description page of Project Settings.

#include "EMP_Zone.h"
#include "EMP_Affectable.h"

AEMP_Zone::AEMP_Zone()
{
	AnomalyName = TEXT("EMP anomaly");
}

void AEMP_Zone::OnAnomalyZoneEntered(AActor* ActivatedBy)
{
	Super::OnAnomalyZoneEntered(ActivatedBy);

	if (ActivatedBy) {

		if (IEMP_Affectable* EMP_Object = Cast<IEMP_Affectable>(ActivatedBy)) {

			// On EMP influence
			EMP_Object->SetEMPState(true);
			
		}
	}
}

void AEMP_Zone::OnAnomalyZoneExited(AActor* ActivatedBy) {

	Super::OnAnomalyZoneExited(ActivatedBy);

	if (ActivatedBy) {

		if (IEMP_Affectable* EMP_Object = Cast<IEMP_Affectable>(ActivatedBy)) {

			// Off EMP influence
			EMP_Object->SetEMPState(false);

		}
	}
}
