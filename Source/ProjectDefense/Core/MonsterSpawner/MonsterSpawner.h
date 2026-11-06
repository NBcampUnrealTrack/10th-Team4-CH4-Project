
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Core/MonsterSpawner/WaveData.h"
#include "MonsterSpawner.generated.h"

class ATriggerBox;

UCLASS()
class PROJECTDEFENSE_API AMonsterSpawner : public AActor
{
	GENERATED_BODY()

public:
	AMonsterSpawner();

public:
	// 서버 GameMode에서 호출
	bool StartWave(int32 WaveNumber);

	// 패배하거나 레벨을 종료할 때 남은 스폰 취소
	void StopSpawning();

protected:
	UPROPERTY(EditInstanceOnly, Category = "Spawn")
	TObjectPtr<UDataTable> WaveTable;

	UPROPERTY(EditInstanceOnly, Category = "Spawn")
	TMap<FName, TObjectPtr<ATriggerBox>> SpawnAreas;
};
