// Fill out your copyright notice in the Description page of Project Settings.


#include "ImportantObjectsCache.h"

void UImportantObjectsCache::AddSpawnedPlayerCharacter(APDPlayerCharacter* PlayerCharacter)
{
	SpawnedPlayerCharacters.Add(PlayerCharacter);
}

void UImportantObjectsCache::RemoveSpawnedPlayerCharacter(APDPlayerCharacter* PlayerCharacter)
{
	SpawnedPlayerCharacters.Remove(PlayerCharacter);
}

const TArray<TObjectPtr<APDPlayerCharacter>>& UImportantObjectsCache::GetSpawnedPlayerCharacters() const
{
	return SpawnedPlayerCharacters;
}

void UImportantObjectsCache::SetBunker(ABunker* InBunker)
{
	Bunker = InBunker;
}

ABunker* UImportantObjectsCache::GetBunker() const
{
	return Bunker;
}

void UImportantObjectsCache::AddSpawnedMonster(APDMonsterCharacter* Monster)
{
	SpawnedMonsters.Add(Monster);
}

void UImportantObjectsCache::RemoveSpawnedMonster(APDMonsterCharacter* Monster)
{
	SpawnedMonsters.Remove(Monster);
}

const TArray<TObjectPtr<APDMonsterCharacter>>& UImportantObjectsCache::GetSpawnedMonsters() const
{
	return SpawnedMonsters;
}
