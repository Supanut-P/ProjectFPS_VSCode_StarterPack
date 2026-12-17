#pragma once

#include "Animation/AnimSingleNodeInstance.h"
#include "D2Pose.generated.h"

/** Layer stance changes on the existing directional clips for the full body only. */
UCLASS(Transient, NotBlueprintable)
class UD2Pose : public UAnimSingleNodeInstance
{
	GENERATED_BODY()
protected:
	virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override;
};
