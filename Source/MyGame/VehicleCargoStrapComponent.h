// Fill out your copyright notice in the Description page of Project Settings

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "CableComponent.h"
#include "VehicleCargoStrapComponent.generated.h"

// Strap nodes on edges of cargos
struct FStrapNode 
{
	TWeakObjectPtr<UPrimitiveComponent> Owner = nullptr;
	FVector LocalPos = FVector::ZeroVector;
	FVector WorldPos = FVector::ZeroVector;
};

// Strap data
USTRUCT(BlueprintType)
struct FStrapData
{
	GENERATED_BODY()
	
	// Strap parts
	UPROPERTY()
	TArray<UCableComponent*> CablePool;

	// Hook A
	UPROPERTY()
	UPrimitiveComponent* CompA = nullptr;

	// Hook B
	UPROPERTY()
	UPrimitiveComponent* CompB = nullptr;

	// ----Strap parameters----

	int32 ActiveSegmentsCount = 0;
	float MaxTension = 0.0f;
	float RestLength = -1.0f;
	float Stretch = 0.0f;
	float OverloadTime = 0.0f;
	float IdleTime = 0.0f;
	float EmptyTime = 0.0f;

	bool bHasHeldCargo = false;
	bool bReleased = false;

	// Array of strap nodes
	TArray<FStrapNode, TInlineAllocator<12>> Nodes;

	// Map of influenced cargos
	TMap<TWeakObjectPtr<UPrimitiveComponent>, FTransform> TrackedCargo;

};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnStrapSnapped, FName, BrokenSocketName);

UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class MYGAME_API UVehicleCargoStrapComponent : public UActorComponent
{
	GENERATED_BODY()

public:	
	// Sets default values for this component's properties
	UVehicleCargoStrapComponent();

	virtual void BeginPlay() override;

	void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	// Returns all tracked cargos
	void GetAllHeldCargo(TSet<UPrimitiveComponent*>& OutCargo) const;

	// Create strap between CompA and CompB
	UFUNCTION(BlueprintCallable, Category = "Cargo || Strap")
	bool CreateStrap(UPrimitiveComponent* CompA, UPrimitiveComponent* CompB, float BreakForce = 80000.0f);

	void BreakStrap(int32 Index);

	// Called when strap snapped
	UPROPERTY(BlueprintAssignable, Category="Cargo | Logistics")
	FOnStrapSnapped OnStrapSnapped;

	// ----Strap physics parameters----

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cargo | Strap")
	float StrapStiffness = 6000.0f;

	// Limit of cable oscillation frequency
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cargo | Strap")
	float MaxOmegaDt = 0.35f;

	// Strap damping coefficient
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cargo | Strap")
	float DampingCoeff = 0.6f;

	// Strap length at the attachment
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cargo | Strap")
	float Tightness = 0.99f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cargo | Strap")
	float OverloadGraceTime = 0.05f;

	// Max force in one node
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cargo | Strap")
	float MaxForceInG = 10.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cargo | Strap")
	float BaseStrapPreload = 0.1f;
	
	// Friction coefficient
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cargo | Strap")
	float Mu = 0.7f;

	// Delay before "forgetting" rest length
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cargo | Strap")
	float RestLengthForgetTime = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cargo | Strap")
	bool bAllowRecapture = false;

	// If breakforce not given in CreateStrap
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cargo | Strap")
	float DefaultBreakForce = 300000.f;

	// Delta V of cargo and vehicle needs to be smaller than this to capture cargo with strap
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cargo | Scan")
	float CaptureMaxRelSpeed = 100.0f;

	// ----Scan parameters----

	// Step of first scan
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cargo | Scan")
	float DefaultScanDistance = 4.0f;

	// Rescan if cargo offset more than this
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cargo | Scan")
	float RescanDistance = 2.0f;

	// ... or rotation more than this
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cargo | Scan")
	float RescanAngleDeg = 2.0f;

	// Rescan frequency
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cargo | Scan")
	float RescanTime = 0.25f;

protected:

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cargo | Visual")
	UMaterialInterface* StrapMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cargo | Visual")
	float CableWidth = 3.5f;

	// Default strap segments amount
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cargo | Visual")
	int32 InitialPoolSize = 8;

private:	

	// Active straps on vehicle
	UPROPERTY()
	TArray<FStrapData> ActiveCables;

	TWeakObjectPtr<UPrimitiveComponent> CachedVehicleRoot;

	// How many straps on every single cargo 
	TMap<UPrimitiveComponent*, int32> TautNodesOnCargo;

	// "Black list" of objects, that not allowed to be captured by straps
	TSet<UPrimitiveComponent*> ReusableRejectedSet;

	// Last scanned and tracked cargos
	TMap<TWeakObjectPtr<UPrimitiveComponent>, FTransform> ReusablePrevTrackedMap;

	// Contains straps that snapped this frame
	TArray<int32> SnappedStraps;

	// Create strap segment
	UCableComponent* AllocateCableSegment(AActor* OwnerVehicle, class UPrimitiveComponent* VehicleMesh);

	// Checks if strap needed to be rescanned
	bool NeedsRescan(FStrapData& Cable, const FTransform& VehicleTranform, float DeltaTime) const;

	// Rescan strap plane for changes
	void RescanStrap(FStrapData& Cable, AActor* OwnerVehicle, UPrimitiveComponent* VehicleRoot, bool bVehiclePhysics);

	// Returns false if nodes geometry is invalid
	bool UpdateNodes(FStrapData& Cable, double& OutLength, bool& OutAnyNodeMoved) const;
	void UpdateVisuals(FStrapData& Cable);
};
