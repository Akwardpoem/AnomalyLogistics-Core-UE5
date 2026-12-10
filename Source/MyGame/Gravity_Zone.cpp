// Fill out your copyright notice in the Description page of Project Settings.


#include "Gravity_Zone.h"
#include "Components/BoxComponent.h"
#include "Components/PrimitiveComponent.h"
#include "PlayerVehicle.h"
#include "Player_Character.h"

AGravity_Zone::AGravity_Zone()
{
	AnomalyName = TEXT("Gravity anomaly");
	PrimaryActorTick.bCanEverTick = true;

	// Initialise gravity component
	GravityForce = CreateDefaultSubobject<URadialForceComponent>(TEXT("GravityForce"));
	GravityForce->SetupAttachment(RootComponent);

	// Gravity parameters
	GravityForce->Radius = 1200.0f;
	GravityForce->Falloff = ERadialImpulseFalloff::RIF_Linear;
	GravityForce->bImpulseVelChange = true;
	GravityForce->bAutoActivate = false;
	GravityForce->ImpulseStrength = 0.0f;
	
	CapturedComponents.Reserve(32);
}

void AGravity_Zone::BeginPlay()
{
	Super::BeginPlay();

	// Turn off anomaly before player enters the trigger zone
	SetActorTickEnabled(false);

	// Trigger zone overlap parameters
	if (TriggerZone)
	{
		TriggerZone->SetCollisionResponseToChannel(ECC_PhysicsBody, ECR_Overlap);
		TriggerZone->SetCollisionResponseToChannel(ECC_Vehicle, ECR_Overlap);

		TriggerZone->OnComponentBeginOverlap.AddDynamic(this, &AGravity_Zone::OnVortexBeginOverlap);
		TriggerZone->OnComponentEndOverlap.AddDynamic(this, &AGravity_Zone::OnVortexEndOverlap);
	}
}

// Called when player enters the trigger zone
void AGravity_Zone::OnAnomalyZoneEntered(AActor* ActivatedBy) {

	Super::OnAnomalyZoneEntered(ActivatedBy);

	if (!bIsTriggered) {

		bIsTriggered = true;
		bIsPulling = true;

		// If gravity force is not initialised
		if (!GravityForce)
		{
			GravityForce = Cast<URadialForceComponent>(GetComponentByClass(URadialForceComponent::StaticClass()));
		}

		// Scan for objects in trigger zone when player enter
		if (TriggerZone)
		{
			TArray<UPrimitiveComponent*> InitialOverlaps;
			TriggerZone->GetOverlappingComponents(InitialOverlaps);
			for (UPrimitiveComponent* Comp : InitialOverlaps)
			{
				if (Comp && Comp->GetOwner() != this && Comp->IsSimulatingPhysics())
				{
					CapturedComponents.AddUnique(Comp);
				}
			}
		}

		// Turn on anomaly
		SetActorTickEnabled(true);

		// 10 seconds timer for discharge anomaly
		GetWorld()->GetTimerManager().SetTimer(DischargeTimerHandle, this, &AGravity_Zone::TriggerDischarge, 10.0f, false);
	}
}

// Function of discharge anomaly
void AGravity_Zone::TriggerDischarge() {

	// Turn off anomaly
	bIsPulling = false;
	SetActorTickEnabled(false);

	// Apply out impulse to all objects in gravity radius
	if (GravityForce) {
		GravityForce->ImpulseStrength = 1000.0f;
		GravityForce->FireImpulse();
		GravityForce->ImpulseStrength = 0.0f;
	}

	// 10 seconds timer for recharge anomaly
	GetWorld()->GetTimerManager().SetTimer(RechargeTimerHandle, this, &AGravity_Zone::ResetAnomaly, 10.0f, false);
}

// Function of anomaly reset to waiting status
void AGravity_Zone::ResetAnomaly() {

	bIsTriggered = false;
	bIsPulling = false;

}

// Main gravity function
void AGravity_Zone::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!bIsTriggered || !GravityForce || !bIsPulling) return;


	const FVector GravityCenter = GravityForce->GetComponentLocation();
	const float Radius = GravityForce->Radius;

	// Gravity parameters
	const float EdgeAccel = 1000.0f;
	const float CoreAccel = 10000.0f;
	const float CoreRadius = 250.0f;

	// Apply gravity force on every object in trigger zone
	for (int32 i = CapturedComponents.Num() - 1; i >= 0; --i)
	{
		UPrimitiveComponent* CaptComp = CapturedComponents[i].Get();
		if (!CaptComp || !CaptComp->IsSimulatingPhysics())
		{
			CapturedComponents.RemoveAtSwap(i);
			continue;
		}

		const FVector ToCenter = GravityCenter - CaptComp->GetComponentLocation();
		const float Dist = ToCenter.Size();

		// Decline every object that is out or in center of gravity radius 
		if (Dist < 5.0f || Dist > Radius) continue;

		const float ClampedDist = FMath::Max(Dist, CoreRadius);
		const float NormDistCoeff = (ClampedDist - CoreRadius) / FMath::Max(1.0f, Radius - CoreRadius);

		float GravityCoeff = FMath::Square(1.0f - NormDistCoeff);
		float AccelCoef = FMath::Lerp(EdgeAccel, CoreAccel, GravityCoeff);

		// Reducing the force applied to the vehicle
		if (CaptComp->GetCollisionObjectType() == ECC_Vehicle) {
			AccelCoef *= 0.1f;
		}

		const FVector ForceDir = ToCenter / Dist;

		CaptComp->AddForce(ForceDir * AccelCoef, NAME_None, true);
	}
}


void AGravity_Zone::OnVortexBeginOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (!OtherComp || OtherActor == this || !OtherComp->IsSimulatingPhysics()) return;
	CapturedComponents.AddUnique(OtherComp);
}


void AGravity_Zone::OnVortexEndOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	if (!OtherComp) return;

	CapturedComponents.RemoveSingleSwap(OtherComp);
}

