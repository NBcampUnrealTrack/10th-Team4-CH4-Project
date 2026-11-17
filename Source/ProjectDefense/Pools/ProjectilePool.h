// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GenericObjectPool/Pool.h"
#include "ProjectilePool.generated.h"

UCLASS()
class PROJECTDEFENSE_API UProjectilePoolSubsystem : public UPoolSubsystem
{
	GENERATED_BODY()

public:
	virtual TObjectPtr<UDataTable> LoadPoolConfigTable() override;
	virtual void PostGet(AActor* PopedActor) override;
	virtual bool IsTargetLevel(UWorld& InWorld) const override;
};
