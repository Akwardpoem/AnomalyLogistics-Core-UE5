// Fill out your copyright notice in the Description page of Project Settings.
// Base class of anomalies

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Anomaly_Base.generated.h"

class UBoxComponent;
class APlayerVehicle;

UCLASS(Abstract)
class MYGAME_API AAnomaly_Base : public AActor
{
	GENERATED_BODY()

public:
	// Sets default values for this actor's properties
	AAnomaly_Base();

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Anomaly | Components")
	UBoxComponent* TriggerZone;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Anomaly | Info")
	FString AnomalyName;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Anomaly | Visual")
	UChildActorComponent* AnomalyVisualEffect;

	// Functions of entering/exiting the anomaly zone
	virtual void OnAnomalyZoneEntered(AActor* ActivatedBy);
	virtual void OnAnomalyZoneExited(AActor* ActivatedBy);


private:

	UFUNCTION()
	void OnOverlapBegin(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION()
	void OnOverlapEnd(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);
};