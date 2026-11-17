// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "ProjectilePoolConfig.generated.h"

/**
 * 
 */

UCLASS(Config=Game, DefaultConfig, meta=(DisplayName="Object Pool Configs"))
class PROJECTDEFENSE_API UProjectilePoolConfig : public  UDeveloperSettings
{
	GENERATED_BODY()
	
public:
	UPROPERTY(Config, EditAnywhere, Category="Projectile Pool Config")	
	TSoftObjectPtr<UDataTable> PoolConfigTable;
	
	UPROPERTY(Config, EditAnywhere, Category="Projectile Pool Config")
	FSoftObjectPath TargetLevel;	
};
