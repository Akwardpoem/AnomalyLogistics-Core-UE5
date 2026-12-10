// Fill out your copyright notice in the Description page of Project Settings.


#include "VehicleCargoStrapComponent.h"
#include "GameFramework/Actor.h"
#include "Engine/World.h"
#include "CollisionQueryParams.h"
#include "Components/PrimitiveComponent.h"
#include "Materials/MaterialInterface.h"

// Sets default values for this component's properties
UVehicleCargoStrapComponent::UVehicleCargoStrapComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
	PrimaryComponentTick.TickGroup = TG_PostPhysics;
}

void UVehicleCargoStrapComponent::BeginPlay()
{
	UActorComponent::BeginPlay();

	if (AActor* OwnerVehicle = GetOwner()) {
		CachedVehicleRoot = Cast<UPrimitiveComponent>(OwnerVehicle->GetRootComponent());
	}

	ActiveCables.Reserve(16);
	TautNodesOnCargo.Reserve(16);
	ReusableRejectedSet.Reserve(16);
	ReusablePrevTrackedMap.Reserve(16);
	SnappedStraps.Reserve(8);
}

UCableComponent* UVehicleCargoStrapComponent::AllocateCableSegment(AActor* OwnerVehicle, UPrimitiveComponent* VehicleMesh)
{
	if (!OwnerVehicle || !OwnerVehicle->GetWorld())
	{
		return nullptr;
	}

	// Create strap component
	UCableComponent* NewCable = NewObject<UCableComponent>(OwnerVehicle);
	if (NewCable) {

		NewCable->RegisterComponent();
		NewCable->AttachToComponent(VehicleMesh, FAttachmentTransformRules::KeepRelativeTransform);

		// Strap parameters
		NewCable->CableWidth = CableWidth;
		NewCable->NumSegments = 1;
		NewCable->bEnableCollision = false;
		NewCable->SolverIterations = 1;
		NewCable->CableForce = FVector::ZeroVector;
		NewCable->CableGravityScale = 0.0f;
		NewCable->SetVisibility(false);
		NewCable->SetCastShadow(false);
		NewCable->bAttachEnd = false;
		NewCable->EndLocation = FVector::ZeroVector;

		NewCable->PrimaryComponentTick.TickGroup = TG_PostPhysics;
		NewCable->AddTickPrerequisiteComponent(this);

		if (StrapMaterial)
		{
			NewCable->SetMaterial(0, StrapMaterial);
		}
		
	}
	return NewCable;
}


bool UVehicleCargoStrapComponent::CreateStrap(UPrimitiveComponent* CompA, UPrimitiveComponent* CompB, float BreakForce)
{
	if (!CompA || !CompB || CompA == CompB) return false;

	AActor* OwnerVehicle = GetOwner();
	if (!OwnerVehicle || !OwnerVehicle->GetWorld()) return false;

	// Get vehicle root
	UPrimitiveComponent* VehicleMesh = CachedVehicleRoot.Get();
	if (!VehicleMesh)
	{
		VehicleMesh = Cast<UPrimitiveComponent>(OwnerVehicle->GetRootComponent());
		CachedVehicleRoot = VehicleMesh;
	}
	if (!VehicleMesh) return false;

	FStrapData NewStrap;
	NewStrap.CompA = CompA;
	NewStrap.CompB = CompB;
	NewStrap.MaxTension = BreakForce;

	for (int32 i = 0; i < InitialPoolSize; ++i)
	{
		// Create new segment component
		if (UCableComponent* NewSegment = AllocateCableSegment(OwnerVehicle, VehicleMesh))
		{
			NewStrap.CablePool.Add(NewSegment);
		}
	}

	ActiveCables.Add(MoveTemp(NewStrap));

	SetComponentTickEnabled(true);
	return true;
}

void UVehicleCargoStrapComponent::BreakStrap(int32 Index) {

	if (!ActiveCables.IsValidIndex(Index)) return;

	// Finds hook A of snapped strap
	const FName SnappedSocket = ActiveCables[Index].CompA ? ActiveCables[Index].CompA->GetFName() : NAME_None;

	for (UCableComponent* Seg : ActiveCables[Index].CablePool)
	{
		if (Seg) {
			Seg->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);
			Seg->DestroyComponent();
		}
	}

	ActiveCables.RemoveAt(Index);

	OnStrapSnapped.Broadcast(SnappedSocket);

	if (ActiveCables.Num() == 0)
	{
		SetComponentTickEnabled(false);
	}
}

void UVehicleCargoStrapComponent::GetAllHeldCargo(TSet<UPrimitiveComponent*>& OutCargo) const
{
	OutCargo.Reset();
	for (const FStrapData& Cable : ActiveCables) 
	{
		// For every strap on vehicle
		for (const TPair<TWeakObjectPtr<UPrimitiveComponent>, FTransform>& Pair : Cable.TrackedCargo)
		{
			if (UPrimitiveComponent* Cargo = Pair.Key.Get())
			{
				if (Cargo->IsSimulatingPhysics())
				{
					OutCargo.Add(Cargo);
				}
			}
		}
	}
}



bool UVehicleCargoStrapComponent::NeedsRescan(FStrapData& Cable, const FTransform& VehicleTranform, float DeltaTime) const{
	if (Cable.ActiveSegmentsCount == 0) return true;
	if (Cable.bReleased && !bAllowRecapture) return false;

	// If strap don't hold any cargo
	if (Cable.TrackedCargo.Num() == 0) {
		Cable.IdleTime += DeltaTime;
		if (Cable.IdleTime >= RescanTime)
		{
			Cable.IdleTime = 0.0f;
			return true;
		}
		return false;
	}

	// If strap holds any cargo
	const double MaxDistSq = FMath::Square(static_cast<double>(RescanDistance));
	const double MaxAngle = FMath::DegreesToRadians(static_cast<double>(RescanAngleDeg));

	// Checks the deviation for each cargo
	for (const TPair<TWeakObjectPtr<UPrimitiveComponent>, FTransform>& Pair : Cable.TrackedCargo)
	{
		UPrimitiveComponent* Cargo = Pair.Key.Get();
		if (!Cargo || !Cargo->IsSimulatingPhysics()) return true;

		const FTransform RelPos = Cargo->GetComponentTransform().GetRelativeTransform(VehicleTranform);

		if (FVector::DistSquared(RelPos.GetLocation(), Pair.Value.GetLocation()) > MaxDistSq) return true;
		if (RelPos.GetRotation().AngularDistance(Pair.Value.GetRotation()) > MaxAngle) return true;
	}
	return false;
}

void UVehicleCargoStrapComponent::RescanStrap(FStrapData& Cable, AActor* OwnerVehicle, UPrimitiveComponent* VehicleRoot, bool bVehiclePhysics) {
	UWorld* World = GetWorld();
	if (!World) return;
	
	// Get strap position
	const FTransform VehicleTransform = OwnerVehicle->GetActorTransform();
	const FVector CompAPos = Cable.CompA->GetComponentLocation();
	const FVector CompBPos = Cable.CompB->GetComponentLocation();

	// Get scan plane vectors
	const FVector StraightLineVec = CompBPos - CompAPos;
	const FVector ScanVec = StraightLineVec.GetSafeNormal();
	const FVector UpVec = OwnerVehicle->GetActorUpVector();

	const double StrapBaseSize = StraightLineVec.Size();

	FCollisionQueryParams Params;
	Params.AddIgnoredActor(OwnerVehicle);
	Params.AddIgnoredComponent(Cable.CompA);
	Params.AddIgnoredComponent(Cable.CompB);

	// Scales up to limit iterations on many straps
	const float AdaptiveStep = (ActiveCables.Num() > 15) ? (DefaultScanDistance * 1.5f) : DefaultScanDistance;
	const int32 StepsCount = FMath::Clamp(FMath::FloorToInt(static_cast<float>(StrapBaseSize) / AdaptiveStep), 2, 200);

	// Contain nodes positions in strap plane
	TArray<FVector2D, TInlineAllocator<12>> NodeHull;

	// Contains node cargo owner
	TArray<UPrimitiveComponent*, TInlineAllocator<12>> NodeHullOwner;

	// Add hook A position
	NodeHull.Add(FVector2D(0.0, 0.0));
	NodeHullOwner.Add(nullptr);

	// Keeps only outer corners of cargo, that contains strap node 
	auto AddPointToHull = [&NodeHull, &NodeHullOwner](const FVector2D& Pt, UPrimitiveComponent* Owner)
	{
		while (NodeHull.Num() >= 2)
		{
			// Get 2 points for a new strap segment
			FVector2D A = NodeHull[NodeHull.Num() - 2];
			FVector2D B = NodeHull[NodeHull.Num() - 1];

			// Pop concave strap nodes
			float Cross = (B.X - A.X) * (Pt.Y - A.Y) - (B.Y - A.Y) * (Pt.X - A.X);
			if (Cross >= 0.0f) {
				NodeHull.Pop();
				NodeHullOwner.Pop();
				continue;
			}

			// Merge nearly collinear strap segments
			FVector2D DirAB = (B - A).GetSafeNormal();
			FVector2D DirBNew = (Pt - B).GetSafeNormal();
			if (FVector2D::DotProduct(DirAB, DirBNew) > 0.996f) {
				NodeHull.Pop();
				NodeHullOwner.Pop();
				continue;
			}
			break;
		}
		NodeHull.Add(Pt);
		NodeHullOwner.Add(Owner);
	};

	// Cache previous held cargos
	ReusablePrevTrackedMap.Reset();
	for (const auto& Elem : Cable.TrackedCargo)
	{
		ReusablePrevTrackedMap.Add(Elem.Key, Elem.Value);
	}
	Cable.TrackedCargo.Reset();
	ReusableRejectedSet.Reset();

	// If ready to scan
	const bool bScan = !(Cable.bReleased && !bAllowRecapture);

	// For every scan step
	for (int32 i = 1;bScan && i < StepsCount; ++i)
	{
		// Scan step position
		float CurrentStepX = i * AdaptiveStep;
		FVector ScanXPoint = CompAPos + (ScanVec * CurrentStepX);
		FVector ScanTop = ScanXPoint + (UpVec * 300.0f);
		FVector ScanBottom = ScanXPoint - (UpVec * 50.0f);

		FHitResult Hit;
		if (!World->LineTraceSingleByChannel(Hit, ScanTop, ScanBottom, ECC_Visibility, Params)) continue;
		
		// Get hitted cargo component
		UPrimitiveComponent* CargoMesh = Hit.GetComponent();

		if (!CargoMesh || !CargoMesh->IsSimulatingPhysics()) continue;

		if (!ReusablePrevTrackedMap.Contains(CargoMesh) && !Cable.TrackedCargo.Contains(CargoMesh))
		{
			if (ReusableRejectedSet.Contains(CargoMesh)) continue;
			
			// Checks cargo to vehicle relative speed
			const FVector VehicleVel = bVehiclePhysics ? VehicleRoot->GetPhysicsLinearVelocityAtPoint(CargoMesh->GetComponentLocation())
				: OwnerVehicle->GetVelocity();
			const double CargoRelSpeed = (CargoMesh->GetPhysicsLinearVelocity() - VehicleVel).Size();

			if (CargoRelSpeed > CaptureMaxRelSpeed)
			{
				ReusableRejectedSet.Add(CargoMesh);
				continue;
			}
		}

		FVector CargoSurfacePoint = Hit.ImpactPoint + (Hit.ImpactNormal * 2.0f);

		const double HeightAboveHooks = FVector::DotProduct(CargoSurfacePoint - ScanXPoint, UpVec);

		// Checks similar height 
		if (HeightAboveHooks > 1.0f)
		{
			AddPointToHull(FVector2D(CurrentStepX, HeightAboveHooks), CargoMesh);
			if (!Cable.TrackedCargo.Contains(CargoMesh))
			{
				Cable.TrackedCargo.Add(CargoMesh, CargoMesh->GetComponentTransform().GetRelativeTransform(VehicleTransform));
			}
		}
	}

	// Add Hook B position
	AddPointToHull(FVector2D(StrapBaseSize, 0.0f), nullptr);

	const int32 StrapSegmentsCount = NodeHull.Num() - 1;
	Cable.ActiveSegmentsCount = StrapSegmentsCount;

	// Rewrite strap nodes
	Cable.Nodes.Reset();
	for (int32 j = 0; j <= StrapSegmentsCount; j++) 
	{
		const FVector WorldPos = CompAPos + (ScanVec * NodeHull[j].X) + (UpVec * NodeHull[j].Y);
		UPrimitiveComponent* Owner = NodeHullOwner[j];

		FStrapNode Node;
		Node.Owner = Owner;
		Node.LocalPos = Owner ? Owner->GetComponentTransform().InverseTransformPosition(WorldPos) : FVector::ZeroVector;
		Node.WorldPos = WorldPos;
		Cable.Nodes.Add(Node);
	}

	// Create missing segments
	while (Cable.CablePool.Num() < StrapSegmentsCount)
	{
		UCableComponent* NewSegment = AllocateCableSegment(OwnerVehicle, VehicleRoot);
		if (!NewSegment) break;
		Cable.CablePool.Add(NewSegment);
	}
}

bool UVehicleCargoStrapComponent::UpdateNodes(FStrapData& Cable, double& OutLength, bool& OutAnyNodeMoved) const
{

	const int32 SegmentsCount = Cable.ActiveSegmentsCount;
	if (SegmentsCount < 1 || Cable.Nodes.Num() != SegmentsCount + 1) return false;

	// Is any node moved
	OutAnyNodeMoved = false;

	const FVector CompAPos = Cable.CompA->GetComponentLocation();
	const FVector CompBPos = Cable.CompB->GetComponentLocation();

	// Check is any node moved
	if (!Cable.Nodes[0].WorldPos.Equals(CompAPos, 0.01) || !Cable.Nodes[SegmentsCount].WorldPos.Equals(CompBPos, 0.01))
	{
		OutAnyNodeMoved = true;
	}

	Cable.Nodes[0].WorldPos = CompAPos;
	Cable.Nodes[SegmentsCount].WorldPos = CompBPos;

	// Update every node world position
	for (int32 j = 1; j < SegmentsCount; j++) 
	{
		UPrimitiveComponent* Owner = Cable.Nodes[j].Owner.Get();
		if (!Owner) return false;

		const FVector UpdatedWorldPosition = Owner->GetComponentTransform().TransformPosition(Cable.Nodes[j].LocalPos);

		// Check is any node moved
		if (!Cable.Nodes[j].WorldPos.Equals(UpdatedWorldPosition, 0.05))
		{
			OutAnyNodeMoved = true;
		}

		Cable.Nodes[j].WorldPos = UpdatedWorldPosition;
	}

	// Count whole strap length after updates
	OutLength = 0.0;

	for (int32 j = 0; j < SegmentsCount; j++) {
		OutLength += FVector::Dist(Cable.Nodes[j].WorldPos, Cable.Nodes[j + 1].WorldPos);
	}
	return true;
}

void UVehicleCargoStrapComponent::UpdateVisuals(FStrapData& Cable)
{
	const int32 SegmentsCount = Cable.ActiveSegmentsCount;
	if (Cable.Nodes.Num() != SegmentsCount + 1) return;

	const FTransform CompBTransform = Cable.CompB->GetComponentTransform();

	for (int32 j = 0; j < Cable.CablePool.Num(); j++) {
		UCableComponent* Segment = Cable.CablePool[j];
		if (!Segment) continue;

		// Hides every extra strap segment
		if (j >= SegmentsCount) {
			if (Segment->IsVisible()) Segment->SetVisibility(false);
			continue;
		}

		// Unhides every needed segment
		if (!Segment->IsVisible()) Segment->SetVisibility(true);

		// Attach last segment to hook B
		if (!Segment->bAttachEnd || Segment->AttachEndTo.OtherActor.Get() != Cable.CompB->GetOwner())
		{
			Segment->bAttachEnd = true;
			Segment->SetAttachEndToComponent(Cable.CompB, NAME_None);
		}

		Segment->SetWorldLocation(Cable.Nodes[j].WorldPos);

		// Last segment ends in hook B, all other segments transforms to Hook B local coordinates
		Segment->EndLocation = (j == SegmentsCount - 1)
			? FVector::ZeroVector
			: CompBTransform.InverseTransformPosition(Cable.Nodes[j + 1].WorldPos);

		// Set visual segment length to exact distance between nodes
		Segment->CableLength = static_cast<float>(FVector::Dist(Cable.Nodes[j].WorldPos, Cable.Nodes[j + 1].WorldPos));
	}
}

void UVehicleCargoStrapComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	UActorComponent::TickComponent(DeltaTime, TickType, ThisTickFunction);

	AActor* OwnerVehicle = GetOwner();
	if (!OwnerVehicle) return;

	// Get vehicle parameters
	UPrimitiveComponent* VehicleRoot = CachedVehicleRoot.Get();
	if (!VehicleRoot)
	{
		VehicleRoot = Cast<UPrimitiveComponent>(OwnerVehicle->GetRootComponent());
		CachedVehicleRoot = VehicleRoot;
	}

	const bool bVehiclePhysics = VehicleRoot && VehicleRoot->IsSimulatingPhysics();

	const FTransform VehicleTransform = OwnerVehicle->GetActorTransform();
	const FVector VehicleUp = OwnerVehicle->GetActorUpVector();

	SnappedStraps.Reset();
	TautNodesOnCargo.Reset();

	// =========================================================================================
	// Scan 1: geometry, length, tension
	// =========================================================================================

	for (int32 i = 0; i < ActiveCables.Num(); i++)
	{
		FStrapData& Cable = ActiveCables[i];
		Cable.Stretch = 0.0f;

		// Break strap if any hook deleted
		if (!Cable.CompA || !Cable.CompB)
		{
			SnappedStraps.AddUnique(i);
			continue;
		}

		bool bRescanned = false;

		// Rescan strap if needed
		if (NeedsRescan(Cable, VehicleTransform, DeltaTime))
		{
			RescanStrap(Cable, OwnerVehicle, VehicleRoot, bVehiclePhysics);
			bRescanned = true;
		}
		
		double Len = 0.0;
		bool bAnyNodeMoved = false;

		if (!UpdateNodes(Cable, Len, bAnyNodeMoved))
		{
			Cable.ActiveSegmentsCount = 0;
			continue;
		}

		// Update visual if strap changes
		if (bRescanned || bAnyNodeMoved)
		{
			UpdateVisuals(Cable);
		}

		const int32 SegmentsCount = Cable.ActiveSegmentsCount;

		// If strap is straight for a long time, stop any scans 
		if (SegmentsCount < 2)
		{
			Cable.EmptyTime += DeltaTime;
			if (Cable.EmptyTime > RestLengthForgetTime)
			{
				Cable.RestLength = -1.0f;
				if (Cable.bHasHeldCargo)
				{
					Cable.bReleased = true;
				}
			}
			Cable.OverloadTime = 0.0f;
			continue;
		}

		Cable.EmptyTime = 0.0f;
		Cable.bHasHeldCargo = true;
		Cable.bReleased = false;

		// Locks initial strap length
		if (Cable.RestLength < 0.0f)
		{
			Cable.RestLength = static_cast<float>(Len) * Tightness;
		}

		// Get strap stretch
		Cable.Stretch = FMath::Max(0.0f, static_cast<float>(Len) - Cable.RestLength);

		// Count how many nodes attached to one cargo
		if (Cable.Stretch > 0.0f)
		{
			for (int32 j = 1; j < SegmentsCount; j++)
			{
				if (UPrimitiveComponent* Cargo = Cable.Nodes[j].Owner.Get())
				{
					TautNodesOnCargo.FindOrAdd(Cargo)++;
				}
			}
		}
	}

	// ===================================================
	// Scan 2: Applying straps force
	// ===================================================
	
	const FVector VehicleVel = OwnerVehicle->GetVelocity();
	const float Dt = FMath::Clamp(DeltaTime, 1.0f / 240.0f, 1.0f / 20.0f);

	// Max stable strap stiffness per mass unit for current frame time
	const float StiffnessCapPerMass = FMath::Square(MaxOmegaDt / Dt);

	for (int32 i = 0; i < ActiveCables.Num(); ++i)
	{
		FStrapData& Cable = ActiveCables[i];
		const int32 SegmentsCount = Cable.ActiveSegmentsCount;

		// Skip small tension force or invalid geometry
		if (Cable.Stretch <= 0.0f || SegmentsCount < 2 || Cable.Nodes.Num() != SegmentsCount + 1)
		{
			Cable.OverloadTime = 0.0f;
			continue;
		}

		bool bOverloaded = false;

		for (int32 j = 1; j < SegmentsCount; j++) 
		{
			// Get node attached cargo 
			UPrimitiveComponent* Cargo = Cable.Nodes[j].Owner.Get();

			if (!Cargo || !Cargo->IsSimulatingPhysics()) continue;

			// World position of current node
			const FVector& NodeWorldPos = Cable.Nodes[j].WorldPos;

			// Direction of node tension force
			const FVector Pull = (Cable.Nodes[j-1].WorldPos - NodeWorldPos).GetSafeNormal() + (Cable.Nodes[j + 1].WorldPos - NodeWorldPos).GetSafeNormal();

			const float BendCoeff = static_cast<float>(Pull.Size());

			// Skip if tension is small
			if (BendCoeff < 0.05f) continue;

			const FVector ClampedPull = Pull / BendCoeff;

			const float Mass = Cargo->GetMass();
				
			// Count how many taut nodes on one cargo
			const int32 TautNodes = FMath::Max(1, TautNodesOnCargo.FindRef(Cargo));

			// Calculate strap tension force
			const float MaxStableK = (Mass * StiffnessCapPerMass) / static_cast<float>(TautNodes);
			const float K = FMath::Min(StrapStiffness, MaxStableK);
			const float Tension = K * Cable.Stretch;

			// If strap is overloaded, start overload timer
			if (Cable.MaxTension > 0.0f && Tension > Cable.MaxTension)
			{
				bOverloaded = true;
			}

			// Count strap tension at node
			float NodeForce = Tension * BendCoeff;


			const FVector VehiclePointVel = bVehiclePhysics ? VehicleRoot->GetPhysicsLinearVelocityAtPoint(NodeWorldPos) : VehicleVel;
			const FVector CargoRelVel = Cargo->GetPhysicsLinearVelocityAtPoint(NodeWorldPos) - VehiclePointVel;
			const float AwaySpeed = -static_cast<float>(FVector::DotProduct(CargoRelVel, ClampedPull));

			// Calculate damping node force if cargo moves away from the strap
			if (AwaySpeed > 0.0f) {
				float Damping = 2.0f * DampingCoeff * BendCoeff * FMath::Sqrt(K * Mass);
				Damping = FMath::Min(Damping, 0.9f * Mass / Dt);
				NodeForce += Damping * AwaySpeed;
			}

			// Clamp force on a single cargo
			const float SafeMaxForce = (Cable.MaxTension > 0.0f) ? (Cable.MaxTension * 1.5f) : (Mass * 980.0f * MaxForceInG);
			FVector NormalForce = (ClampedPull * NodeForce).GetClampedToMaxSize(SafeMaxForce); 

			// Calculate max strap friction force
			const float TotalNormalPressure = BaseStrapPreload + NormalForce.Size();
			float MaxStaticFriction = TotalNormalPressure * Mu;

			// Calculate horizontal friction force to resist sliding
			const float VerticalSpeed = FVector::DotProduct(CargoRelVel, VehicleUp);
			const FVector HorizontalRelVel = CargoRelVel - (VehicleUp * VerticalSpeed);
			const FVector AntiSlipForce = (-HorizontalRelVel * Mass) / Dt;
			const FVector FrictionForce = AntiSlipForce.GetClampedToMaxSize(MaxStaticFriction);

			Cargo->AddForce(NormalForce+ FrictionForce, NAME_None, false);

			// Damping cargo rotation relative to vehicle
			const FVector RelAngVel = Cargo->GetPhysicsAngularVelocityInRadians() - (bVehiclePhysics ? VehicleRoot->GetPhysicsAngularVelocityInRadians() : FVector::ZeroVector);
			const float SafeAngDamp = FMath::Min(8.0f, 0.4f / Dt);
			Cargo->AddTorqueInRadians(-RelAngVel * SafeAngDamp, NAME_None, true);
			
		}

		// If strap is overloaded
		if (bOverloaded)
		{
			Cable.OverloadTime += DeltaTime;
			if (Cable.OverloadTime >= OverloadGraceTime)
			{
				SnappedStraps.AddUnique(i);
			}
		}
		else
		{
			Cable.OverloadTime = 0.0f;
		}
	}
	// If had snapped straps break them
	if (SnappedStraps.Num() > 0)
	{
		SnappedStraps.Sort(TGreater<int32>());
		for (int32 Index : SnappedStraps)
		{
			BreakStrap(Index);
		}
	}
}


	