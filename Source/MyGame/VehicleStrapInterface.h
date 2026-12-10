// Interface that connects Vehicle hooks with the player

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "VehicleStrapInterface.generated.h"

UINTERFACE(MinimalAPI, Blueprintable)
class UVehicleStrapInterface : public UInterface {
	GENERATED_BODY() 
};

class MYGAME_API IVehicleStrapInterface
{
	GENERATED_BODY()

public:
	// Create strap between ComponentA and ComponentB
	virtual bool RequestStrapBetweenHooks(UPrimitiveComponent* ComponentA, UPrimitiveComponent* ComponentB, float BreakForce) = 0;
};
