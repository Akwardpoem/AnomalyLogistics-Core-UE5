// Fill out your copyright notice in the Description page of Project Settings.hhhhh

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "PhysicsEngine/PhysicsConstraintComponent.h"
#include "CableComponent.h"
#include "VehicleCargoStrapComponent.generated.h"

struct FStrapNode 
{
	TWeakObjectPtr<UPrimitiveComponent> Owner = nullptr;
	FVector LocalPos = FVector::ZeroVector;
	FVector WorldPos = FVector::ZeroVector;
};

USTRUCT(BlueprintType)

struct FStrapData
{
	GENERATED_BODY()
	
	UPROPERTY()
	TArray<UCableComponent*> CablePool;

	UPROPERTY()
	UPrimitiveComponent* CompA = nullptr;

	UPROPERTY()
	UPrimitiveComponent* CompB = nullptr;

	// Внутренние данные троса

	int32 ActiveSegmentsCount = 0;
	float MaxTension = 0.0f;
	float RestLength = -1.0f;
	//Растяжение за текущий кадр
	float Stretch = 0.0f;

	float OverloadTime = 0.0f;
	float IdleCheckTimer = 0.0f;
	float EmptyTime = 0.0f;

	bool bHasHeldCargo = false;
	bool bReleased = false;

	TArray<FStrapNode, TInlineAllocator<12>> Nodes;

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

	void BeginPlay();

	void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	UFUNCTION(BlueprintCallable, Category = "Cargo || Strap")
	bool CreateStrap(UPrimitiveComponent* CompA, UPrimitiveComponent* CompB, float BreakForce = 80000.0f);

	UPROPERTY(BlueprintAssignable, Category="Cargo | Logistics")
	FOnStrapSnapped OnStrapSnapped;

	// Физика троса

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cargo | Strap")
	float StrapStiffness = 6000.0f; //Сила натяжения троса

	 //Предел устойчивости: omega * dt не должно превышать это число (0.2 .. 0.5).
	//UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cargo | Strap")
	float MaxOmegaDt = 0.35f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cargo | Strap")
	float DampingCoeff = 0.6f; //Разное для каждого типа троса

	// Длина троса при первом контакте с грузом (если груз вылетит, то трос будет провисать)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cargo | Strap")
	float Tightness = 0.99f;

	// Время удержания груза при перенапряжении троса
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cargo | Strap")
	float OverloadGraceTime = 0.05f;

	// Максимум силы на один узел в g
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cargo | Strap")
	float MaxForceInG = 10.0f;

	// Время освобождения троса
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cargo | Strap")
	float RestLengthForgetTime = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cargo | Strap")
	bool bAllowRecapture = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cargo | Strap")
	float DefaultBreakForce = 300000.f;

	// Дельта V груза и машиды должна быть меньше, чтобы захватить груз
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cargo | Scan")
	float CaptureMaxRelSpeed = 100.0f;

	// Сканирование

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cargo | Scan")
	float ScanStepDistance = 4.0f;  //Подогнать число

	// Пересканировать, если смещение больше чем...
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cargo | Scan")
	float RescanDistance = 2.0f;

	// ... или повернулся более чем на...
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cargo | Scan")
	float RescanAngleDeg = 2.0f;

	// Частота сканирования
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cargo | Scan")
	float IdleRescanTime = 0.25f;

protected:

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cargo | Visual")
	UMaterialInterface* StrapMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cargo | Visual")
	float CableWidth = 3.5f;

	// Базовое количество сегментов троса
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cargo | Visual")
	int32 InitialPoolSize = 8;

private:	
	UPROPERTY()
	TArray<FStrapData> ActiveCables;

	TWeakObjectPtr<UPrimitiveComponent> CachedVehicleRoot;

	TMap<UPrimitiveComponent*, int32> ReusableTautNodesMap;
	TSet<UPrimitiveComponent*> ReusableRejectedSet;

	// Груз, который трос держал до этого сканирования
	TMap<TWeakObjectPtr<UPrimitiveComponent>, FTransform> ReusablePrevTrackedMap;

	TArray<int32> ReusableToBreakArray;

	UCableComponent* AllocateCableSegment(AActor* OwnerVehicle, class UPrimitiveComponent* VehicleMesh);

	bool NeedsRescan(FStrapData& Cable, const FTransform& VehicleTranform, float DeltaTime) const;
	void RescanStrap(FStrapData& Cable, AActor* OwnerVehicle, UPrimitiveComponent* VehicleRoot, bool bVehiclePhysics);

	bool UpdateNodes(FStrapData& Cable, double& OutLength, bool& OutAnyNodeMoved) const;
	void UpdateVisuals(FStrapData& Cable);
	void BreakStrap(int32 Index);

	//UFUNCTION()
	//void HandleConstraintBroken(UPhysicsConstraintComponent* BrokenConstraint);
	
};
