// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "PoolConfig.generated.h"

/**
 * 
 */
UCLASS(Abstract, Config=Game, DefaultConfig, meta=(DisplayName="Object Pool Config"))
class PROJECTDEFENSE_API UPoolConfig : public UDeveloperSettings
{
	GENERATED_BODY()
	
public:
	UPROPERTY(Config, EditAnywhere, Category="===PoolConfigTable===")	
	TSoftObjectPtr<UDataTable> PoolConfigTable;
};
