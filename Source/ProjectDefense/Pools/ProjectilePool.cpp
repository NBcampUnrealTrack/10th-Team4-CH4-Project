// Fill out your copyright notice in the Description page of Project Settings.


#include "ProjectilePool.h"

#include "ProjectilePoolConfig.h"
#include "Projectiles/ProjectileBase.h"

TObjectPtr<UDataTable> UProjectilePoolSubsystem::LoadPoolConfigTable()
{
	Super::LoadPoolConfigTable();
	
	const UProjectilePoolConfig* PoolConfig = GetDefault<UProjectilePoolConfig>();
	JASSERT_NULLPTR(IsValid(PoolConfig)
		, "PoolConfigTable is not valid");
	
	auto LoadedTable = PoolConfig->PoolConfigTable.LoadSynchronous();
	JASSERT_NULLPTR(IsValid(LoadedTable)
		, "Failed to load PoolConfigTable");
	
	return LoadedTable;	
}

void UProjectilePoolSubsystem::PostGet(AActor* PopedActor)
{
	Super::PostGet(PopedActor);
	
	AProjectileBase* Projectile = Cast<AProjectileBase>(PopedActor);
	JASSERT(IsValid(Projectile), "PopedActor is not a valid AProjectileBase");
	
	Projectile->SetWakeTime(GetWorld()->GetTimeSeconds());
}

bool UProjectilePoolSubsystem::IsTargetLevel(UWorld& InWorld) const
{
	Super::IsTargetLevel(InWorld);
	
	const UProjectilePoolConfig* PoolConfig = GetDefault<UProjectilePoolConfig>();
	if (InWorld.GetName() != PoolConfig->TargetLevel.GetAssetFName())
	{
		JLog("Skipping pool initialization for world %s, target level is %s"
			, *InWorld.GetName()
			, *PoolConfig->TargetLevel.GetAssetName());
		return false;
	}
	
	return true;
}