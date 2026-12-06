// Fill out your copyright notice in the Description page of Project Settings.


#include "Gravity_Zone.h"
#include "Components/BoxComponent.h"
#include "Components/PrimitiveComponent.h"
#include "PlayerVehicle.h"
#include "Player_Character.h"

AGravity_Zone::AGravity_Zone()
{
	AnomalyName = TEXT("Гравитационный вихрь");

	
	// Создаем компонент физической силы Chaos
	GravityForce = CreateDefaultSubobject<URadialForceComponent>(TEXT("GravityForce"));
	GravityForce->SetupAttachment(RootComponent);

	// НАСТРОЙКА ВОРОНКИ:
	GravityForce->Radius = 1200.0f; // Радиус действия вихря (можно немного увеличить)

	GravityForce->Falloff = ERadialImpulseFalloff::RIF_Linear;

	GravityForce->bImpulseVelChange = true;
	GravityForce->bAutoActivate = false;

	GravityForce->ForceStrength = 0.0f;

	bIsTriggered = false;
	
	CapturedComponents.Reserve(32);
}

void AGravity_Zone::BeginPlay()
{
	Super::BeginPlay();
	SetActorTickEnabled(false);

	if (TriggerZone)
	{
		TriggerZone->SetCollisionResponseToChannel(ECC_PhysicsBody, ECR_Overlap);
		//TriggerZone->SetCollisionResponseToChannel(ECC_Vehicle, ECR_Overlap);

		TriggerZone->OnComponentBeginOverlap.AddDynamic(this, &AGravity_Zone::OnVortexBeginOverlap);
		TriggerZone->OnComponentEndOverlap.AddDynamic(this, &AGravity_Zone::OnVortexEndOverlap);
	}
}

void AGravity_Zone::OnAnomalyZoneEntered(AActor* ActivatedBy) {

	Super::OnAnomalyZoneEntered(ActivatedBy);

	if (!bIsTriggered) {

		bIsTriggered = true;

		if (!GravityForce)
		{
			GravityForce = Cast<URadialForceComponent>(GetComponentByClass(URadialForceComponent::StaticClass()));
		}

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

		SetActorTickEnabled(true);

		if (GEngine) {
			GEngine->AddOnScreenDebugMessage(-1, 4.f, FColor::Purple, TEXT("Вход в зону гравитационного вихря"));
		}

		GetWorld()->GetTimerManager().SetTimer(DischargeTimerHandle, this, &AGravity_Zone::TriggerDischarge, 10.0f, false);
	}
}

void AGravity_Zone::TriggerDischarge() {

	if (GravityForce) {
		GravityForce->ForceStrength = 1500000.0f;

		GravityForce->FireImpulse();

		GravityForce->ForceStrength = 0.0f;
		GravityForce->SetActive(false);
		bIsTriggered = false;
	}

	if (GEngine) {
		GEngine->AddOnScreenDebugMessage(-1, 4.f, FColor::Orange, TEXT("Выброс!"));
	}
	GetWorld()->GetTimerManager().SetTimer(RechargeTimerHandle, this, &AGravity_Zone::ResetAnomaly, 10.0f, false);
}

void AGravity_Zone::ResetAnomaly() {

	bIsTriggered = false;

	if (GEngine) {
		GEngine->AddOnScreenDebugMessage(-1, 4.f, FColor::Green, TEXT("Перезарядка вихря"));
	}
}

void AGravity_Zone::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!bIsTriggered || !GravityForce) return;

	const FVector VortexCenter = GravityForce->GetComponentLocation();
	const float Radius = GravityForce->Radius;

	const float EdgeAccel = 1000.0f;
	const float CoreAccel = 10000.0f;
	const float CoreRadius = 250.0f;

	for (int32 i = CapturedComponents.Num() - 1; i >= 0; --i)
	{
		UPrimitiveComponent* PrimComp = CapturedComponents[i].Get();
		if (!PrimComp || !PrimComp->IsSimulatingPhysics())
		{
			CapturedComponents.RemoveAtSwap(i);
			continue;
		}

		const FVector ToCenter = VortexCenter - PrimComp->GetComponentLocation();
		const float Dist = ToCenter.Size();

		if (Dist < 5.0f || Dist > Radius) continue;

		const float ClampedDist = FMath::Max(Dist, CoreRadius);
		const float NormDist = (ClampedDist - CoreRadius) / FMath::Max(1.0f, Radius - CoreRadius);

		float GravityCurve = FMath::Square(1.0f - NormDist);
		float CurrentAccel = FMath::Lerp(EdgeAccel, CoreAccel, GravityCurve);

		if (PrimComp->GetCollisionObjectType() == ECC_Vehicle) {
			CurrentAccel *= 0.1f;
		}

		const FVector PullDir = ToCenter / Dist;

		PrimComp->AddForce(PullDir * CurrentAccel, NAME_None, true);
	}
}

void AGravity_Zone::OnVortexBeginOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherbodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (!OtherComp || OtherActor == this || !OtherComp->IsSimulatingPhysics()) return;
	CapturedComponents.AddUnique(OtherComp);
}

void AGravity_Zone::OnVortexEndOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	if (!OtherComp) return;

	CapturedComponents.RemoveSingleSwap(OtherComp);
}

