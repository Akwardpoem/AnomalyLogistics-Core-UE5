// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "PhysicsEngine/PhysicsConstraintComponent.h"
#include "CableComponent.h"
#include "VehicleCargoStrapComponent.generated.h"

USTRUCT(BlueprintType) 
struct FStrapData
{
	GENERATED_BODY()

	UPROPERTY()
	UPhysicsConstraintComponent* ConstraintComp = nullptr;
	
	UPROPERTY()
	TArray<UCableComponent*> CablePool;

	UPROPERTY()
	UPrimitiveComponent* CompA = nullptr;

	UPROPERTY()
	UPrimitiveComponent* CompB = nullptr;

	int32 ActiveSegmentsCount = 0;

	TMap<TWeakObjectPtr<UPrimitiveComponent>, FVector> TrackedCargoLocalPosition;

	float IdleCheckTimer = 0.0f;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnStrapSnapped, FName, BrokenSocketName);


UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class MYGAME_API UVehicleCargoStrapComponent : public UActorComponent
{
	GENERATED_BODY()

public:	
	// Sets default values for this component's properties
	UVehicleCargoStrapComponent();

	void BeginPlay();

	bool CreateStrap(UPrimitiveComponent* CompA, UPrimitiveComponent* CompB, float BreakForce);

	void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	UPROPERTY(BlueprintAssignable, Category="Cargo | Logistics")
	FOnStrapSnapped OnStrapSnapped;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cargo | Strap")
	float SpringStiffness = 8000.0f; //Сила натяжения троса

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cargo | Strap")
	float DampingCoeff = 5.0f; //Разное для каждого типа троса

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cargo | Scan")
	float ScanStepDistance = 4.0f;  //Подогнать число

protected:

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cargo | Visual")
	UMaterialInterface* StrapMaterial;

private:	
	UPROPERTY()
	TArray<FStrapData> ActiveCables;

	UFUNCTION()
	void HandleConstraintBroken(UPhysicsConstraintComponent* BrokenConstraint);
	class UCableComponent* AllocateCableSegment(AActor* OwnerVehicle, class UPrimitiveComponent* VehicleMesh);
	
};
