// Interface that connect objects with EMP anomaly

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "EMP_Affectable.generated.h"

UINTERFACE(MinimalAPI, Blueprintable)
class UEMP_Affectable : public UInterface
{
	GENERATED_BODY()
};

class MYGAME_API IEMP_Affectable
{
	GENERATED_BODY()

public:
	// Change object EMP state
	virtual void SetEMPState(bool bIsAffected) {}
};