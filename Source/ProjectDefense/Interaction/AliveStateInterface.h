// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "AliveStateInterface.generated.h"

// This class does not need to be modified.
UINTERFACE(MinimalAPI)
class UAliveStateInterface : public UInterface
{
	GENERATED_BODY()
};

/**
 * 
 */
class PROJECTDEFENSE_API IAliveStateInterface
{
	GENERATED_BODY()

public:
	virtual bool IsAlive() = 0;
};
