// Fill out your copyright notice in the Description page of Project Settings.


#include "EMP_Zone.h"
#include "PlayerVehicle.h" 
#include "EMP_Affectable.h"
#include "ChaosWheeledVehicleMovementComponent.h" 

AEMP_Zone::AEMP_Zone()
{
	AnomalyName = TEXT("Электромагнитная буря (EMP)");
}

void AEMP_Zone::OnAnomalyZoneEntered(AActor* ActivatedBy)
{
	Super::OnAnomalyZoneEntered(ActivatedBy);

	if (ActivatedBy) {

		if (IEMP_Affectable* EMP_Object = Cast<IEMP_Affectable>(ActivatedBy)) {

			EMP_Object->SetEMPState(true);
			
			if (GEngine) {
				GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Red, TEXT("EMP Зона"));
			}
		}
	}
}

void AEMP_Zone::OnAnomalyZoneExited(AActor* ActivatedBy) {

	Super::OnAnomalyZoneExited(ActivatedBy);

	if (ActivatedBy) {

		if (IEMP_Affectable* EMP_Object = Cast<IEMP_Affectable>(ActivatedBy)) {

			EMP_Object->SetEMPState(false);

			if (GEngine) {
				GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Green, TEXT("Выход из EMP Зоны"));
			}
		}
	}
}
