// Fill out your copyright notice in the Description page of Project Settings.


#include "VehicleCargoStrapComponent.h"
#include "GameFramework/Actor.h"
#include "DrawDebugHelpers.h"
#include "Components/PrimitiveComponent.h"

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

	ActiveCables.Reserve(8);
}

UCableComponent* UVehicleCargoStrapComponent::AllocateCableSegment(AActor* OwnerVehicle, UPrimitiveComponent* VehicleMesh)
{
	UCableComponent* NewCable = NewObject<UCableComponent>(OwnerVehicle);
	if (NewCable) {

		NewCable->RegisterComponent();
		NewCable->AttachToComponent(VehicleMesh, FAttachmentTransformRules::KeepRelativeTransform);

		NewCable->CableWidth = 3.5f;
		NewCable->NumSegments = 1;
		NewCable->SetVisibility(false);
		NewCable->SolverIterations = 1;
		NewCable->PrimaryComponentTick.TickGroup = TG_PostPhysics;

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
	if (!CompA || !CompB) return false;

	AActor* OwnerVehicle = GetOwner();
	if (!OwnerVehicle) return false;

	UPrimitiveComponent* VehicleMesh = Cast<UPrimitiveComponent>(OwnerVehicle->GetRootComponent());
	if (!VehicleMesh) return false;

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

	/*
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
	FStrapData NewStrap;
	NewStrap.ConstraintComp = NewConstraint;
	NewStrap.CompA = CompA;
	NewStrap.CompB = CompB;

	for (int32 i = 0; i < 15; ++i) 
	{
		if (UCableComponent* NewSegment = AllocateCableSegment(OwnerVehicle, VehicleMesh))
		{
			NewStrap.CablePool.Add(NewSegment);
		}
	}

	ActiveCables.Add(NewStrap);

	SetComponentTickEnabled(true);
	//ActiveCableSockets.Add(NewConstraint, CompA->GetFName());
	//FStrapInstanceData Data;
	//Data.ConstraintComp = NewConstraint;
	//Data.CableComp = NewCable;
	//Data.AttachedSocket = VehicleSocketName;
	//

	return true;
}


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

void UVehicleCargoStrapComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	UActorComponent::TickComponent(DeltaTime, TickType, ThisTickFunction);

	AActor* OwnerVehicle = GetOwner();
	if (!OwnerVehicle) return;

	FTransform VehicleTransform = OwnerVehicle->GetActorTransform();
	FTransform InvVehicleTransform = VehicleTransform.Inverse();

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
				if (GetWorld()->LineTraceSingleByChannel(Hit, TraceStart, TraceEnd, ECC_Visibility, Params))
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
		/*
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
}
	