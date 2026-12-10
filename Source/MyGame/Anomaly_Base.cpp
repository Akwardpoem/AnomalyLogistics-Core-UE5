// Fill out your copyright notice in the Description page of Project Settings.


#include "Anomaly_Base.h"
#include "Components/BoxComponent.h"
#include "Player_Character.h"
#include "PlayerVehicle.h"

AAnomaly_Base::AAnomaly_Base()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = false;

	// Default anomaly values
	TriggerZone = CreateDefaultSubobject<UBoxComponent>(TEXT("TriggerZone"));
	RootComponent = TriggerZone;
	TriggerZone->SetCollisionProfileName(TEXT("Trigger"));

	AnomalyName = TEXT("Unknown anomaly");
}

// Called when the game starts or when spawned
void AAnomaly_Base::BeginPlay()
{
	Super::BeginPlay();

	TriggerZone->OnComponentBeginOverlap.AddDynamic(this, &AAnomaly_Base::OnOverlapBegin);
	TriggerZone->OnComponentEndOverlap.AddDynamic(this, &AAnomaly_Base::OnOverlapEnd);
	
}

void AAnomaly_Base::OnAnomalyZoneEntered(AActor* ActivatedBy)
{
	UE_LOG(LogTemp, Warning, TEXT("Entering base anomaly: %s"), *AnomalyName);
}

void AAnomaly_Base::OnAnomalyZoneExited(AActor* ActivatedBy)
{
	UE_LOG(LogTemp, Warning, TEXT("Exiting base anomaly: %s"), *AnomalyName);
}

void AAnomaly_Base::OnOverlapBegin(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (OtherActor && OtherActor != this) {
		
		// Calling enter function
		if (OtherActor->IsA(APlayerVehicle::StaticClass()) || OtherActor->IsA(APlayer_Character::StaticClass())) {

			OnAnomalyZoneEntered(OtherActor);
		}
	}
}

void AAnomaly_Base::OnOverlapEnd(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	if (OtherActor && OtherActor != this)
	{
		// Calling exit function
		if (OtherActor->IsA(APlayerVehicle::StaticClass()) || OtherActor->IsA(APlayer_Character::StaticClass()))
		{
			OnAnomalyZoneExited(OtherActor);
		}
	}
}
