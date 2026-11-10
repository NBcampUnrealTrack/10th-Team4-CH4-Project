
#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "WaveData.generated.h"

class APDMonsterCharacter;

USTRUCT(BlueprintType)
struct FMonsterSpawnData
{
	GENERATED_BODY()

	// 어떤 TriggerBox 중에서 생성할지
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TArray<FName> SpawnAreaNames = { NAME_None };

	// 무작위로 생성할 몬스터들 목록
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TArray<TSubclassOf<APDMonsterCharacter>> MonsterClasses = { nullptr };

	// 생성할 몬스터 수
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 SpawnCount = 1;
};

USTRUCT(BlueprintType)
struct FSubWaveData
{
	GENERATED_BODY()

	// 웨이브가 시작된 시점으로부터 몇 초 뒤인지
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float SpawnTime = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TArray<FMonsterSpawnData> SpawnGroups = { FMonsterSpawnData{} };
};

USTRUCT(BlueprintType)
struct FWaveData : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TArray<FSubWaveData> SubWaves = { FSubWaveData {} };
};