// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "ImportantObjectsCache.generated.h"

class APDMonsterCharacter;
class ABunker;
class APDPlayerCharacter;
/**
 *
 */
UCLASS()
class PROJECTDEFENSE_API UImportantObjectsCache : public UWorldSubsystem
{
	GENERATED_BODY()
public:
	void AddSpawnedPlayerCharacter(APDPlayerCharacter* PlayerCharacter);
	void RemoveSpawnedPlayerCharacter(APDPlayerCharacter* PlayerCharacter);
	const TArray<TObjectPtr<APDPlayerCharacter>>& GetSpawnedPlayerCharacters() const;

	void SetBunker(ABunker* InBunker);
	UFUNCTION(BlueprintCallable)
	ABunker* GetBunker() const;

	void AddSpawnedMonster(APDMonsterCharacter* Monster);
	void RemoveSpawnedMonster(APDMonsterCharacter* Monster);
	const TArray<TObjectPtr<APDMonsterCharacter>>& GetSpawnedMonsters() const;

protected:
	UPROPERTY()
	TArray<TObjectPtr<APDPlayerCharacter>> SpawnedPlayerCharacters;

	UPROPERTY()
	TObjectPtr<ABunker> Bunker;

	UPROPERTY()
	TArray<TObjectPtr<APDMonsterCharacter>> SpawnedMonsters;
};
