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

	// Trigger zone of anomaly
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Anomaly | Components")
	UBoxComponent* TriggerZone;

	// Anomaly name
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Anomaly | Info")
	FString AnomalyName;

	// Anomaly visual effect
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Anomaly | Visual")
	UChildActorComponent* AnomalyVisualEffect = nullptr;

	// Called when player enters trigger zone
	virtual void OnAnomalyZoneEntered(AActor* ActivatedBy);

	// Called when player exits trigger zone
	virtual void OnAnomalyZoneExited(AActor* ActivatedBy);


private:

	// Called when anomaly starts overlapping objects
	UFUNCTION()
	void OnOverlapBegin(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	// Called when anomaly ends overlapping objects
	UFUNCTION()
	void OnOverlapEnd(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);
};