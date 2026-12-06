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
	// Безопасный вызов натяжения троса без кастов к конкретному классу машины
	virtual bool RequestStrapBetweenSockets(UPrimitiveComponent* ComponentA,UPrimitiveComponent* ComponentB, float BreakForce) = 0;
};
