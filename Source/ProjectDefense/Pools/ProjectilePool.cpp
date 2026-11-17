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
