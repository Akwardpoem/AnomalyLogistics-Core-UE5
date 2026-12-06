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
	ReusableTautNodesMap.Reserve(16);
	ReusableRejectedSet.Reserve(16);
	ReusablePrevTrackedMap.Reserve(16);
	ReusableToBreakArray.Reserve(8);
}

UCableComponent* UVehicleCargoStrapComponent::AllocateCableSegment(AActor* OwnerVehicle, UPrimitiveComponent* VehicleMesh)
{
	if (!OwnerVehicle || !OwnerVehicle->GetWorld())
	{
		return nullptr;
	}

	UCableComponent* NewCable = NewObject<UCableComponent>(OwnerVehicle);
	if (NewCable) {

		NewCable->RegisterComponent();
		NewCable->AttachToComponent(VehicleMesh, FAttachmentTransformRules::KeepRelativeTransform);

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
		//NewStrap.CablePool.Add(NewCable);
		
	}
	return NewCable;
}


bool UVehicleCargoStrapComponent::CreateStrap(UPrimitiveComponent* CompA, UPrimitiveComponent* CompB, float BreakForce)
{
	if (!CompA || !CompB || CompA == CompB) return false;

	AActor* OwnerVehicle = GetOwner();
	if (!OwnerVehicle || !OwnerVehicle->GetWorld()) return false;

	// Находим меш автомобиля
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

	for (int32 i = 0; i < 15; ++i)
	{
		if (UCableComponent* NewSegment = AllocateCableSegment(OwnerVehicle, VehicleMesh))
		{
			NewStrap.CablePool.Add(NewSegment);
		}
	}

	ActiveCables.Add(MoveTemp(NewStrap));

	SetComponentTickEnabled(true);

	/*
	UPhysicsConstraintComponent* NewConstraint = NewObject<UPhysicsConstraintComponent>(OwnerVehicle);
	if (!NewConstraint) return false;

	NewConstraint->RegisterComponent();
	//NewConstraint->AttachToComponent(CompA, FAttachmentTransformRules::SnapToTargetNotIncludingScale);

	FVector LocA = CompA->GetComponentLocation();
	FVector LocB = CompB->GetComponentLocation();
	NewConstraint->SetWorldLocation((LocA + LocB) / 2);

	float Distance = FVector::Dist(LocA, LocB);

	NewConstraint->ConstraintInstance.SetLinearXLimit(ELinearConstraintMotion::LCM_Limited, 15.0f);
	NewConstraint->ConstraintInstance.SetLinearYLimit(ELinearConstraintMotion::LCM_Limited, 15.0f);
	NewConstraint->ConstraintInstance.SetLinearZLimit(ELinearConstraintMotion::LCM_Limited, 15.0f);

	NewConstraint->ConstraintInstance.ProfileInstance.LinearLimit.bSoftConstraint = true;
	NewConstraint->ConstraintInstance.ProfileInstance.bDisableCollision = false;
	NewConstraint->ConstraintInstance.SetDisableCollision(true);

	NewConstraint->SetConstrainedComponents(CompA, NAME_None, CompB, NAME_None);

	NewConstraint->SetLinearBreakable(true, BreakForce);

	FScriptDelegate BrokenDelegate;
	BrokenDelegate.BindUFunction(this, GET_FUNCTION_NAME_CHECKED(UVehicleCargoStrapComponent, HandleConstraintBroken));
	NewConstraint->OnConstraintBroken.Add(BrokenDelegate);

	
	NewConstraint->SetDisableCollision(false);

	NewConstraint->ConstraintInstance.SetAngularSwing1Limit(EAngularConstraintMotion::ACM_Free, 0.0f);
	NewConstraint->ConstraintInstance.SetAngularSwing2Limit(EAngularConstraintMotion::ACM_Free, 0.0f);
	NewConstraint->ConstraintInstance.SetAngularTwistLimit(EAngularConstraintMotion::ACM_Free, 0.0f);
	

	FTransform VehicleTransform = VehicleMesh->GetComponentTransform();
	FTransform LocalFrame1 = FTransform(VehicleTransform.InverseTransformPosition(LocA));
	FTransform LocalFrame2 = FTransform(VehicleTransform.InverseTransformPosition(LocB));

	NewConstraint->ConstraintInstance.SetRefFrame(EConstraintFrame::Frame1, LocalFrame1);
	NewConstraint->ConstraintInstance.SetRefFrame(EConstraintFrame::Frame2, LocalFrame2);

	NewConstraint->OnConstraintBroken.AddDynamic(this, &UVehicleCargoStrapComponent::HandleConstraintBroken);

	NewConstraint->SetHiddenInGame(false);
	NewConstraint->bVisualizeComponent = true;
	*/
	
	//ActiveCableSockets.Add(NewConstraint, CompA->GetFName());
	//FStrapInstanceData Data;
	//Data.ConstraintComp = NewConstraint;
	//Data.CableComp = NewCable;
	//Data.AttachedSocket = VehicleSocketName;
	//

	return true;
}

/*
void UVehicleCargoStrapComponent::HandleConstraintBroken(UPhysicsConstraintComponent* BrokenConstraint) {

	if (GEngine) GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Red, TEXT("Кабель уничтожен"));

	int32 Foundindex = INDEX_NONE;

	for (int32 i = 0; i < ActiveCables.Num(); ++i) {
		if (ActiveCables[i].ConstraintComp == BrokenConstraint || (ActiveCables[i].ConstraintComp && ActiveCables[i].ConstraintComp->ConstraintInstance.IsBroken()))
		{
			Foundindex = i;
			break;
		}
	}

	if (Foundindex != INDEX_NONE) {

		FStrapData TargetCable = ActiveCables[Foundindex];

		FName SnappedSocket = TargetCable.CompA ? TargetCable.CompA->GetFName() : NAME_None;
		
		for (UCableComponent* CableSegment : TargetCable.CablePool)
		{
			if (CableSegment)
			{
				CableSegment->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);
				CableSegment->DestroyComponent();
			}
		}

		for (const auto& Cargo : TargetCable.TrackedCargoLocalPosition) {
			UPrimitiveComponent* CargoMesh = Cargo.Key.Get();
			CargoMesh->SetAngularDamping(0.05f);
		}

		if (TargetCable.ConstraintComp) TargetCable.ConstraintComp->DestroyComponent();

		ActiveCables.RemoveAt(Foundindex);

		OnStrapSnapped.Broadcast(SnappedSocket);
	}

	if (ActiveCables.Num() == 0)
	{
		SetComponentTickEnabled(false);
	}
}
*/



void UVehicleCargoStrapComponent::BreakStrap(int32 Index) {

	if (GEngine) {
		GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Red, TEXT("Трос порван"));
	}
	if (!ActiveCables.IsValidIndex(Index)) return;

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



bool UVehicleCargoStrapComponent::NeedsRescan(FStrapData& Cable, const FTransform& VehicleTranform, float DeltaTime) const{
	if (Cable.ActiveSegmentsCount == 0) return true;
	if (Cable.bReleased && !bAllowRecapture) return false;

	if (Cable.TrackedCargo.Num() == 0) {
		Cable.IdleCheckTimer += DeltaTime;
		if (Cable.IdleCheckTimer >= IdleRescanTime)
		{
			Cable.IdleCheckTimer = 0.0f;
			return true;
		}
		return false;
	}

	const double MaxDistSq = FMath::Square(static_cast<double>(RescanDistance));
	const double MaxAngle = FMath::DegreesToRadians(static_cast<double>(RescanAngleDeg));

	for (const TPair<TWeakObjectPtr<UPrimitiveComponent>, FTransform>& Pair : Cable.TrackedCargo)
	{
		UPrimitiveComponent* Cargo = Pair.Key.Get();
		if (!Cargo || !Cargo->IsSimulatingPhysics()) return true;

		const FTransform Rel = Cargo->GetComponentTransform().GetRelativeTransform(VehicleTranform);

		if (FVector::DistSquared(Rel.GetLocation(), Pair.Value.GetLocation()) > MaxDistSq) return true;
		if (Rel.GetRotation().AngularDistance(Pair.Value.GetRotation()) > MaxAngle) return true;
	}
	return false;
}



void UVehicleCargoStrapComponent::RescanStrap(FStrapData& Cable, AActor* OwnerVehicle, UPrimitiveComponent* VehicleRoot, bool bVehiclePhysics) {
	UWorld* World = GetWorld();
	if (!World) return;
	
	const FTransform VehicleTransform = OwnerVehicle->GetActorTransform();
	const FVector StartPos = Cable.CompA->GetComponentLocation();
	const FVector EndPos = Cable.CompB->GetComponentLocation();

	const FVector FullLineVec = EndPos - StartPos;
	const double TotalDistance = FullLineVec.Size();
	const FVector ScanDir = FullLineVec.GetSafeNormal();
	const FVector UpDir = OwnerVehicle->GetActorUpVector();

	FCollisionQueryParams Params;
	Params.AddIgnoredActor(OwnerVehicle);
	Params.AddIgnoredComponent(Cable.CompA);
	Params.AddIgnoredComponent(Cable.CompB);

	const float AdaptiveStep = (ActiveCables.Num() > 15) ? (ScanStepDistance * 1.5f) : ScanStepDistance;
	const int32 StepsCount = FMath::Clamp(FMath::FloorToInt(static_cast<float>(TotalDistance) / AdaptiveStep), 2, 200);

	TArray<FVector2D, TInlineAllocator<12>> Hull2D;
	TArray<UPrimitiveComponent*, TInlineAllocator<12>> HullOwner;
	Hull2D.Add(FVector2D(0.0, 0.0));
	HullOwner.Add(nullptr);

	auto AddPointToHull = [&Hull2D, &HullOwner](const FVector2D& Pt, UPrimitiveComponent* Owner)
	{
		while (Hull2D.Num() >= 2)
		{
			FVector2D A = Hull2D[Hull2D.Num() - 2];
			FVector2D B = Hull2D[Hull2D.Num() - 1];
			float Cross = (B.X - A.X) * (Pt.Y - A.Y) - (B.Y - A.Y) * (Pt.X - A.X);
			if (Cross >= 0.0f) {
				Hull2D.Pop();
				HullOwner.Pop();
				continue;
			}
			FVector2D DirAB = (B - A).GetSafeNormal();
			FVector2D DirBNew = (Pt - B).GetSafeNormal();
			if (FVector2D::DotProduct(DirAB, DirBNew) > 0.996f) {
				Hull2D.Pop();
				HullOwner.Pop();
				continue;
			}
			break;
		}
		Hull2D.Add(Pt);
		HullOwner.Add(Owner);
	};

	ReusablePrevTrackedMap.Reset();
	for (const auto& Elem : Cable.TrackedCargo)
	{
		ReusablePrevTrackedMap.Add(Elem.Key, Elem.Value);
	}
	Cable.TrackedCargo.Reset();
	ReusableRejectedSet.Reset();

	const bool bScan = !(Cable.bReleased && !bAllowRecapture);

	for (int32 i = 1;bScan && i < StepsCount; ++i)
	{
		float CurrentX = i * AdaptiveStep;
		FVector TracePivot = StartPos + (ScanDir * CurrentX);
		FVector TraceStart = TracePivot + (UpDir * 300.0f);
		FVector TraceEnd = TracePivot - (UpDir * 50.0f);

		FHitResult Hit;
		if (!World->LineTraceSingleByChannel(Hit, TraceStart, TraceEnd, ECC_Visibility, Params)) continue;
		
		UPrimitiveComponent* CargoMesh = Hit.GetComponent();

		if (!CargoMesh || !CargoMesh->IsSimulatingPhysics()) continue;

		if (!ReusablePrevTrackedMap.Contains(CargoMesh) && !Cable.TrackedCargo.Contains(CargoMesh))
		{
			if (ReusableRejectedSet.Contains(CargoMesh)) continue;

			const FVector Support = bVehiclePhysics ? VehicleRoot->GetPhysicsLinearVelocityAtPoint(CargoMesh->GetComponentLocation())
				: OwnerVehicle->GetVelocity();
			const double RelSpeed = (CargoMesh->GetPhysicsLinearVelocity() - Support).Size();

			if (RelSpeed > CaptureMaxRelSpeed)
			{
				ReusableRejectedSet.Add(CargoMesh);
				continue;
			}
		}

		FVector SurfacePoint = Hit.ImpactPoint + (Hit.ImpactNormal * 2.0f);
		const double HeightY = FVector::DotProduct(SurfacePoint - TracePivot, UpDir);

		if (HeightY > 1.0f)
		{
			AddPointToHull(FVector2D(CurrentX, HeightY), CargoMesh);
			if (!Cable.TrackedCargo.Contains(CargoMesh))
			{
				Cable.TrackedCargo.Add(CargoMesh, CargoMesh->GetComponentTransform().GetRelativeTransform(VehicleTransform));
			}
		}
	}
	AddPointToHull(FVector2D(TotalDistance, 0.0f), nullptr);

	const int32 NeededSegments = Hull2D.Num() - 1;
	Cable.ActiveSegmentsCount = NeededSegments;

	Cable.Nodes.Reset();
	for (int32 j = 0; j <= NeededSegments; j++) {
		const FVector WorldPos = StartPos + (ScanDir * Hull2D[j].X) + (UpDir * Hull2D[j].Y);
		UPrimitiveComponent* Owner = HullOwner[j];

		FStrapNode Node;
		Node.Owner = Owner;
		Node.LocalPos = Owner ? Owner->GetComponentTransform().InverseTransformPosition(WorldPos) : FVector::ZeroVector;
		Node.WorldPos = WorldPos;
		Cable.Nodes.Add(Node);
	}

	while (Cable.CablePool.Num() < NeededSegments)
	{
		UCableComponent* NewSegment = AllocateCableSegment(OwnerVehicle, VehicleRoot);
		if (!NewSegment) break;
		Cable.CablePool.Add(NewSegment);
	}
}



bool UVehicleCargoStrapComponent::UpdateNodes(FStrapData& Cable, double& OutLength, bool& OutAnyNodeMoved) const
{
	const int32 N = Cable.ActiveSegmentsCount;
	if (N < 1 || Cable.Nodes.Num() != N + 1) return false;

	OutAnyNodeMoved = false;

	const FVector NewStart = Cable.CompA->GetComponentLocation();
	const FVector NewEnd = Cable.CompB->GetComponentLocation();

	if (!Cable.Nodes[0].WorldPos.Equals(NewStart, 0.01) || !Cable.Nodes[N].WorldPos.Equals(NewEnd, 0.01))
	{
		OutAnyNodeMoved = true;
	}

	Cable.Nodes[0].WorldPos = NewStart;
	Cable.Nodes[N].WorldPos = NewEnd;

	for (int32 j = 1; j < N; j++) {
		UPrimitiveComponent* Owner = Cable.Nodes[j].Owner.Get();
		if (!Owner) return false;
		const FVector UpdatedWorld = Owner->GetComponentTransform().TransformPosition(Cable.Nodes[j].LocalPos);
		if (!Cable.Nodes[j].WorldPos.Equals(UpdatedWorld, 0.05))
		{
			OutAnyNodeMoved = true;
		}
		Cable.Nodes[j].WorldPos = UpdatedWorld;
	}

	OutLength = 0.0;
	for (int32 j = 0; j < N; j++) {
		OutLength += FVector::Dist(Cable.Nodes[j].WorldPos, Cable.Nodes[j + 1].WorldPos);
	}
	return true;
}



void UVehicleCargoStrapComponent::UpdateVisuals(FStrapData& Cable)
{
	const int32 N = Cable.ActiveSegmentsCount;
	if (Cable.Nodes.Num() != N + 1) return;

	const FTransform CompBTransform = Cable.CompB->GetComponentTransform();

	for (int32 j = 0; j < Cable.CablePool.Num(); j++) {
		UCableComponent* Seg = Cable.CablePool[j];
		if (!Seg) continue;

		if (j >= N) {
			if (Seg->IsVisible()) Seg->SetVisibility(false);
			continue;
		}
		if (!Seg->IsVisible()) Seg->SetVisibility(true);

		if (!Seg->bAttachEnd || Seg->AttachEndTo.OtherActor.Get() != Cable.CompB->GetOwner())
		{
			Seg->bAttachEnd = true;
			Seg->SetAttachEndToComponent(Cable.CompB, NAME_None);
		}

		Seg->SetWorldLocation(Cable.Nodes[j].WorldPos);

		// Для последнего сегмента конец точно в центре CompB (ZeroVector).
		// Для промежуточных — переводим мировую позицию следующего узла в локальные координаты CompB.
		Seg->EndLocation = (j == N - 1)
			? FVector::ZeroVector
			: CompBTransform.InverseTransformPosition(Cable.Nodes[j + 1].WorldPos);

		Seg->CableLength = static_cast<float>(FVector::Dist(Cable.Nodes[j].WorldPos, Cable.Nodes[j + 1].WorldPos));
	}
}

void UVehicleCargoStrapComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	UActorComponent::TickComponent(DeltaTime, TickType, ThisTickFunction);

	AActor* OwnerVehicle = GetOwner();
	if (!OwnerVehicle) return;

	UPrimitiveComponent* VehicleRoot = CachedVehicleRoot.Get();
	if (!VehicleRoot)
	{
		VehicleRoot = Cast<UPrimitiveComponent>(OwnerVehicle->GetRootComponent());
		CachedVehicleRoot = VehicleRoot;
	}

	const bool bVehiclePhysics = VehicleRoot && VehicleRoot->IsSimulatingPhysics();

	const FTransform VehicleTransform = OwnerVehicle->GetActorTransform();
	const FVector VehicleUp = OwnerVehicle->GetActorUpVector();

	ReusableToBreakArray.Reset();
	ReusableTautNodesMap.Reset();

	// =========================================================================================
	// Проход 1: геометрия, длина, растяжение
	// =========================================================================================

	for (int32 i = 0; i < ActiveCables.Num(); i++)
	{
		FStrapData& Cable = ActiveCables[i];
		Cable.Stretch = 0.0f;

		if (!Cable.CompA || !Cable.CompB)
		{
			ReusableToBreakArray.AddUnique(i);
			continue;
		}

		bool bRescanned = false;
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

		if (bRescanned || bAnyNodeMoved)
		{
			UpdateVisuals(Cable);
		}

		const int32 N = Cable.ActiveSegmentsCount;
		if (N < 2)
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

		if (Cable.RestLength < 0.0f)
		{
			Cable.RestLength = static_cast<float>(Len) * Tightness;
		}

		Cable.Stretch = FMath::Max(0.0f, static_cast<float>(Len) - Cable.RestLength);

		if (Cable.Stretch > 0.0f)
		{
			for (int32 j = 1; j < N; j++)
			{
				if (UPrimitiveComponent* Cargo = Cable.Nodes[j].Owner.Get())
				{
					ReusableTautNodesMap.FindOrAdd(Cargo)++;
				}
			}
		}
	}

	// ===================================================
	// Проход 2: Применение силы натяжения тросов
	// ===================================================
	
	const FVector VehicleVelFallback = OwnerVehicle->GetVelocity();
	const float Dt = FMath::Clamp(DeltaTime, 1.0f / 240.0f, 1.0f / 20.0f);
	const float StiffnessCapPerMass = FMath::Square(MaxOmegaDt / Dt);

	for (int32 i = 0; i < ActiveCables.Num(); ++i)
	{
		FStrapData& Cable = ActiveCables[i];
		const int32 N = Cable.ActiveSegmentsCount;

		if (Cable.Stretch <= 0.0f || N < 2 || Cable.Nodes.Num() != N + 1)
		{
			Cable.OverloadTime = 0.0f;
			continue;
		}

		bool bOverloaded = false;

		for (int32 j = 1; j < N; j++) {
			UPrimitiveComponent* Cargo = Cable.Nodes[j].Owner.Get();

			if (!Cargo || !Cargo->IsSimulatingPhysics()) continue;

			const FVector& Pj = Cable.Nodes[j].WorldPos;

			const FVector Pull = (Cable.Nodes[j-1].WorldPos - Pj).GetSafeNormal() + (Cable.Nodes[j + 1].WorldPos - Pj).GetSafeNormal();
			const float PullLen = static_cast<float>(Pull.Size());
			if (PullLen < 0.05f) continue;
			const FVector Dir = Pull / PullLen;

			const float Mass = Cargo->GetMass();
			const int32 TautNodes = FMath::Max(1, ReusableTautNodesMap.FindRef(Cargo));

			const float MaxStableK = (Mass * StiffnessCapPerMass) / static_cast<float>(TautNodes);

			const float K = FMath::Min(StrapStiffness, MaxStableK);

			const float Tension = K * Cable.Stretch;

			if (Cable.MaxTension > 0.0f && Tension > Cable.MaxTension)
			{
				bOverloaded = true;
			}

			float ForceMag = Tension * PullLen;

			const FVector Support = bVehiclePhysics ? VehicleRoot->GetPhysicsLinearVelocityAtPoint(Pj) : VehicleVelFallback;
			const FVector Rel = Cargo->GetPhysicsLinearVelocityAtPoint(Pj) - Support;
			const float Away = -static_cast<float>(FVector::DotProduct(Rel, Dir));
			if (Away > 0.0f) {
				float C = 2.0f * DampingCoeff * PullLen * FMath::Sqrt(K * Mass);
				C = FMath::Min(C, 0.9f * Mass / Dt);
				ForceMag += C * Away;
			}

			const float SafeMaxForce = (Cable.MaxTension > 0.0f) ? (Cable.MaxTension * 1.5f) : (Mass * 980.0f * MaxForceInG);
			FVector NormalForce = (Dir * ForceMag).GetClampedToMaxSize(SafeMaxForce); 

			//const float DownwardMag = FVector::DotProduct(NormalForce, -VehicleUp);
			//const FVector HorizontalForce = NormalForce + (VehicleUp * DownwardMag);

			const float VerticalAway = FVector::DotProduct(Rel, VehicleUp);
			FVector VerticalBrakeForce = FVector::ZeroVector;
			if (VerticalAway > 0.0f)
			{
				const float SafeVertDamp = FMath::Min(4.0f, 0.25f / Dt);
				VerticalBrakeForce = -VehicleUp * (VerticalAway * Mass * SafeVertDamp);
			}

			//const float MinGripForce = Mass * 980.0f;
			const float BaseStrapPreload = 0.1f;
			const float Mu = 0.7f;
			
			const float TotalNormalPressure = BaseStrapPreload + NormalForce.Size();
			float MaxStaticFriction = TotalNormalPressure * Mu;

			const FVector HorizontalRelVel = Rel - (VehicleUp * VerticalAway);

			FVector AntiSlipForce = (-HorizontalRelVel * Mass) / Dt;
			const FVector FrictionForce = AntiSlipForce.GetClampedToMaxSize(MaxStaticFriction);


			//const float SafeFrictionGain = FMath::Min(25.0f, 0.8f / Dt);
			//const FVector FrictionForce = (-HorizontalRelVel * (Mass * SafeFrictionGain)).GetClampedToMaxSize(FMath::Max(NormalForce.Size(), MinGripForce) * 0.85f);

			//Cargo->AddForce(NormalForce + FrictionForce, NAME_None, false);

			Cargo->AddForce(NormalForce + VerticalBrakeForce + FrictionForce, NAME_None, false);

			const FVector RelAngVel = Cargo->GetPhysicsAngularVelocityInRadians() - (bVehiclePhysics ? VehicleRoot->GetPhysicsAngularVelocityInRadians() : FVector::ZeroVector);
			const float SafeAngDamp = FMath::Min(8.0f, 0.4f / Dt);
			Cargo->AddTorqueInRadians(-RelAngVel * SafeAngDamp, NAME_None, true);
			
		}

		if (bOverloaded)
		{
			Cable.OverloadTime += DeltaTime;
			if (Cable.OverloadTime >= OverloadGraceTime)
			{
				ReusableToBreakArray.AddUnique(i);
			}
		}
		else
		{
			Cable.OverloadTime = 0.0f;
		}
	}
	if (ReusableToBreakArray.Num() > 0)
	{
		ReusableToBreakArray.Sort(TGreater<int32>());
		for (int32 Index : ReusableToBreakArray)
		{
			BreakStrap(Index);
		}
	}

	/*
	for (FStrapData& Cable : ActiveCables)
	{
		if (!Cable.ConstraintComp || !Cable.CompA || !Cable.CompB) continue;

		// =============================
		//  1. Проверка состояния покоя
		// =============================

		bool bNeedsGeometryUpdate = (Cable.ActiveSegmentsCount == 0);

		if (!bNeedsGeometryUpdate) {
			if (Cable.TrackedCargoLocalPosition.Num() > 0) {
				for (auto& TrackedPair : Cable.TrackedCargoLocalPosition) {
					UPrimitiveComponent* Cargo = TrackedPair.Key.Get();
					if (!Cargo || !Cargo->IsSimulatingPhysics()) {
						bNeedsGeometryUpdate = true;
						break;
					}

					FVector CurrentLocalPos = InvVehicleTransform.TransformPosition(Cargo->GetComponentLocation());
					if (FVector::DistSquared(CurrentLocalPos, TrackedPair.Value) > 0.25f) {
						bNeedsGeometryUpdate = true;
						break;
					}
				}
			}
			else
			{
				Cable.IdleCheckTimer += DeltaTime;
				if (Cable.IdleCheckTimer >= 0.25f)
				{
					Cable.IdleCheckTimer = 0.0f;
					bNeedsGeometryUpdate = true;
				}
			}
		}

		// ==============================
		// 2. Обновление состояния троса
		// ==============================

		if (bNeedsGeometryUpdate)
		{

			FVector StartPos = Cable.CompA->GetComponentLocation();
			FVector EndPos = Cable.CompB->GetComponentLocation();

			FVector FullLineVec = EndPos - StartPos;
			float TotalDistance = FullLineVec.Size();
			FVector ScanDir = FullLineVec.GetSafeNormal();
			FVector UpDir = OwnerVehicle->GetActorUpVector();

			FCollisionQueryParams Params;
			Params.AddIgnoredActor(OwnerVehicle);
			Params.AddIgnoredComponent(Cable.CompA);
			Params.AddIgnoredComponent(Cable.CompB);

			int32 StepsCount = FMath::Clamp(FMath::FloorToInt(TotalDistance / ScanStepDistance), 2, 200);

			TArray<FVector2D, TInlineAllocator<16>> Hull2D;
			Hull2D.Add(FVector2D(0.0f, 0.0f));

			auto AddPointToHull = [&Hull2D](const FVector2D& Pt)
			{
				while (Hull2D.Num() >= 2)
				{
					FVector2D A = Hull2D[Hull2D.Num() - 2];
					FVector2D B = Hull2D[Hull2D.Num() - 1];
					float Cross = (B.X - A.X) * (Pt.Y - A.Y) - (B.Y - A.Y) * (Pt.X - A.X);
					if (Cross >= 0.0f) {
						Hull2D.Pop();
						continue;
					}
					FVector2D DirAB = (B - A).GetSafeNormal();
					FVector2D DirBNew = (Pt - B).GetSafeNormal();
					if (FVector2D::DotProduct(DirAB, DirBNew) > 0.996f) {
						Hull2D.Pop();
						continue;
					}
					break;
				}
				Hull2D.Add(Pt);
			};
			Cable.TrackedCargoLocalPosition.Empty();

			for (int32 i = 1; i < StepsCount; ++i)
			{
				float CurrentX = i * ScanStepDistance;
				FVector TracePivot = StartPos + (ScanDir * CurrentX);
				FVector TraceStart = TracePivot + (UpDir * 300.0f);
				FVector TraceEnd = TracePivot - (UpDir * 50.0f);

				FHitResult Hit;
				if (!World->LineTraceSingleByChannel(Hit, TraceStart, TraceEnd, ECC_Visibility, Params))
				{
					UPrimitiveComponent* CargoMesh = Hit.GetComponent();

					if (CargoMesh && CargoMesh->IsSimulatingPhysics()) {

						FVector SurfacePoint = Hit.ImpactPoint + (Hit.ImpactNormal * 2.0f);
						float HeightY = FVector::DotProduct(SurfacePoint - TracePivot, UpDir);

						if (HeightY > 1.0f)
						{
							AddPointToHull(FVector2D(CurrentX, HeightY));

							if (!Cable.TrackedCargoLocalPosition.Contains(CargoMesh))
							{
								Cable.TrackedCargoLocalPosition.Add(CargoMesh, InvVehicleTransform.TransformPosition(CargoMesh->GetComponentLocation()));
							}
						}

					}
				}
			}
			AddPointToHull(FVector2D(TotalDistance, 0.0f));

			int32 NeededSegments = Hull2D.Num() - 1;
			Cable.ActiveSegmentsCount = NeededSegments;

			if (NeededSegments > Cable.CablePool.Num())
			{
				int32 ElementToSpawn = NeededSegments - Cable.CablePool.Num();
				UPrimitiveComponent* VehicleMesh = Cast<UPrimitiveComponent>(OwnerVehicle->GetRootComponent());
				for (int32 m = 0; m < ElementToSpawn; m++) {
					if (UCableComponent* NewSegment = AllocateCableSegment(OwnerVehicle, VehicleMesh))
					{
						Cable.CablePool.Add(NewSegment);
					}
				}
			}
			for (UCableComponent* Seg : Cable.CablePool)
			{
				if (Seg) Seg->SetVisibility(false);
			}

			for (int32 j = 0; j < NeededSegments; ++j)
			{
				UCableComponent* CableSegment = Cable.CablePool[j];
				if (!CableSegment) continue;

				FVector CurrentPoint = StartPos + (ScanDir * Hull2D[j].X) + (UpDir * Hull2D[j].Y);
				FVector NextPoint = StartPos + (ScanDir * Hull2D[j+1].X) + (UpDir * Hull2D[j+1].Y);

				CableSegment->SetVisibility(true);
				CableSegment->SetWorldLocation(CurrentPoint);
				CableSegment->bAttachEnd = true;
				CableSegment->SetAttachEndToComponent(Cable.CompB, NAME_None);

				if (j == NeededSegments - 1)
				{
					CableSegment->EndLocation = FVector::ZeroVector;
				}
				else
				{
					CableSegment->EndLocation = Cable.CompB->GetComponentTransform().InverseTransformPosition(NextPoint);
				}
				float SegDist = FVector::Dist(CurrentPoint, NextPoint);
				CableSegment->CableLength = SegDist;
				CableSegment->MarkRenderStateDirty();

				//DrawDebugSphere(GetWorld(), CurrentPoint, 6.0f, 4, FColor::Red, false, 0.0f, 0, 1.0f);
			}
		}

		// =========================================================================
		// 3. ЛЕГКИЙ ШАГ: СТАТИЧЕСКИЙ ПРИЖИМ (Каждый кадр по готовому CablePool)
		// =========================================================================

		if (Cable.TrackedCargoLocalPosition.Num() > 0 && Cable.ActiveSegmentsCount >= 2)
		{
			
			float CableLength = 0.0f;

			for (int32 k = 1; k < Cable.ActiveSegmentsCount; k++) {
				if (Cable.CablePool[k - 1] && Cable.CablePool[k])
				{
					FVector PtPrev = Cable.CablePool[k - 1]->GetRelativeLocation();
					FVector PtCurr = Cable.CablePool[k]->GetRelativeLocation();
					CableLength += FVector::Dist(PtPrev, PtCurr);
				}
			}

			FVector CompBRel = InvVehicleTransform.TransformPosition(Cable.CompB->GetComponentLocation());
			if (Cable.CablePool[Cable.ActiveSegmentsCount - 1])
			{
				FVector LastNodeRel = Cable.CablePool[Cable.ActiveSegmentsCount - 1]->GetRelativeLocation();
				CableLength += FVector::Dist(LastNodeRel, CompBRel);
			}

			FVector CompARel = Cable.CablePool[0]->GetRelativeLocation();
			float DirectDistance = FVector::Dist(CompARel, CompBRel);

			float BaseTension = FMath::Max(0.0f, CableLength - DirectDistance) * SpringStiffness;

			FVector VehicleUp = OwnerVehicle->GetActorUpVector();
			FVector VehicleVel = OwnerVehicle->GetVelocity();
			UPrimitiveComponent* VehicleRootPrim = Cast<UPrimitiveComponent>(OwnerVehicle->GetRootComponent());
			FVector VehicleAngVel = VehicleRootPrim ? VehicleRootPrim->GetPhysicsAngularVelocityInRadians() : FVector::ZeroVector;
			

			for (const auto& TrackedPair : Cable.TrackedCargoLocalPosition) {
				UPrimitiveComponent* CargoMesh = TrackedPair.Key.Get();
				if (!CargoMesh || !CargoMesh->IsSimulatingPhysics()) continue;

				FVector CargoLoc = CargoMesh->GetComponentLocation();
				FVector Offset = CargoLoc - OwnerVehicle->GetActorLocation();
				FVector SupportVel = VehicleVel + FVector::CrossProduct(VehicleAngVel, Offset);
				FVector CargoVel = CargoMesh->GetComponentVelocity();

				FVector NetTensionForce = FVector::ZeroVector;

				FVector RelVel = CargoVel - SupportVel;

				for (int32 k = 1; k < Cable.ActiveSegmentsCount; k++) {
					if (!Cable.CablePool[k - 1] || !Cable.CablePool[k]) continue;

					FVector P_prev = Cable.CablePool[k - 1]->GetComponentLocation();
					FVector P_curr = Cable.CablePool[k]->GetComponentLocation();
					FVector P_next = (k == Cable.ActiveSegmentsCount - 1) ? Cable.CompB->GetComponentLocation() : Cable.CablePool[k + 1]->GetComponentLocation();

					FVector T1 = (P_prev - P_curr).GetSafeNormal();
					FVector T2 = (P_next - P_curr).GetSafeNormal();

					NetTensionForce += (T1 + T2) * BaseTension;
				}

				float VerticalForceMag = FVector::DotProduct(NetTensionForce, VehicleUp);

				FVector HorisontalForce = NetTensionForce - (VehicleUp * VerticalForceMag);

				float VerticalRelSpeed = FVector::DotProduct(RelVel, VehicleUp);
				FVector AntiBounceForce = (VerticalRelSpeed > 5.0f) ? (VehicleUp * VerticalForceMag) : FVector::ZeroVector;

				FVector FinalForce = (HorisontalForce + AntiBounceForce);  //.GetClampedToMaxSize(CargoMesh->GetMass() * 3000.0f);

				CargoMesh->AddForce(FinalForce, NAME_None, false);

				//FVector DampingAccel = (-RelVel * DampingCoeff);
				//CargoMesh->AddForce(DampingAccel, NAME_None, true);

				FVector RelAngVel = CargoMesh->GetPhysicsAngularVelocityInRadians() - VehicleAngVel;
				FVector AntiRollTorque = ( -RelAngVel * (DampingCoeff * 15.0f));
				CargoMesh->AddTorqueInRadians(AntiRollTorque, NAME_None, true);
			}
				
		}

		//FVector LastValidSurfacePoint = StartPos;
		//bool bInsideCargoContour = false;
		
		TArray<FVector, TInlineAllocator<32>> RawSurfacePoints;
		RawSurfacePoints.Add(StartPos);

		TSet <UPrimitiveComponent*> AffectedCargo;
		FVector AccumulationForce = FVector::ZeroVector;
		
		

					//PathPoints.Add(SurfacePoint);
					//LastValidSurfacePoint = SurfacePoint;
					//float TargetLineZ = FMath::Lerp(StartPos.Z, EndPoint.Z, 0.5f);
					//float Deformation = EdgeLocationA.Z - TargetLineZ;

					//FVector DeformationVector = SurfacePoint - TracePivot;

					
					if (DeformationVector.Z > 0.0f)
					{

						FVector CargoVelocity = CargoMesh->GetComponentVelocity();

						FVector PushForce = -(DeformationVector * SpringStiffness) + (CargoVelocity * DampingCoeff);

						CargoMesh->AddForce(PushForce/ StepsCount, NAME_None, false);

						//
						FVector PushDownForceVector =  -DeformationVector * SpringStiffness * CargoMesh->GetMass();

						CargoMesh->AddForce(PushDownForceVector, NAME_None, false);

						//VisualCable->EndLocation = VisualCable->GetComponentTransform().InverseTransformPosition(EdgeLocationA);

						DrawDebugLine(GetWorld(), BoxTopEdge, ClosestPoitOnline, FColor::Blue, false, 0.0f, 0, 1.5f);
						//
					}
					
				}
			}
		}
		
		RawSurfacePoints.Add(EndPos);

		// 2. Построение выпуклой оболочки среза 

		TArray<FVector2D, TInlineAllocator<32>> PlanePoints2D;
		for (const FVector& PT : RawSurfacePoints)
		{
			float X = FVector::DotProduct(PT - StartPos, ScanDir);
			float Y = FVector::DotProduct(PT - StartPos, UpDir);
			PlanePoints2D.Add(FVector2D(X, Y));
		}

		// 3. Фильтр коллинеарности (лишние точки--)
		
		TArray<FVector, TInlineAllocator<16>> PathPoints;
		for (int32 k = 0; k < Hull2D.Num(); ++k) 
		{
			FVector WorldPt = StartPos + (ScanDir * Hull2D[k].X) + (UpDir * Hull2D[k].Y);
			PathPoints.Add(WorldPt);
		}
		
		int32 NeededSegments = PathPoints.Num() - 1;

		if (NeededSegments > Cable.CablePool.Num())
		{
			int32 ElementsToSpawn = NeededSegments - Cable.CablePool.Num();
			AActor* OwnerVehicle = GetOwner();
			UPrimitiveComponent* VehicleMesh = Cast<UPrimitiveComponent>(OwnerVehicle->GetRootComponent());

			for (int32 m = 0; m < ElementsToSpawn; ++m)
			{
				if (UCableComponent* NewSegment = AllocateCableSegment(OwnerVehicle, VehicleMesh))
				{
					Cable.CablePool.Add(NewSegment);
				}
			}
		}

		for (UCableComponent* Strap : Cable.CablePool)
		{
			if (Strap) Strap->SetVisibility(false);
		}

		int32 ActiveCableCount = FMath::Min(PathPoints.Num() - 1, Cable.CablePool.Num());

		
		
		if (CurrentlyPressedCargo.Contains(Constraint)) 
		{
			VisualCable->EndLocation = VisualCable->GetComponentTransform().InverseTransformPosition(EndPoint);
			CurrentlyPressedCargo.Remove(Constraint);
			if (GEngine) {
				GEngine->AddOnScreenDebugMessage(-1, 2.f, FColor::Orange, TEXT("Ящик выскользнул из - под троса!"));
			}
		}
		*/
}
	