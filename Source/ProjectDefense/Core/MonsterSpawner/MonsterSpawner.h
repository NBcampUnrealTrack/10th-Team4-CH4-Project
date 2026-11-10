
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

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

public:
	// 총 웨이브 수 반환
	int32 GetWaveCount() const;

public:
	// 서버 GameMode에서 호출
	bool StartWave(int32 WaveNumber);

	// 패배하거나 레벨을 종료할 때 남은 스폰 취소
	void StopSpawning();

private:
	// 웨이브 정보가 올바른지 검사
	bool ValidateWaveData(const FWaveData& WaveData) const;

	// 실행 시간이 된 서브 웨이브 생성
	void SpawnDueSubWaves();

	// 특정 구역의 생성 묶음 실행
	void SpawnGroup(const FMonsterSpawnData& Group);

	// 위치를 뽑아 몬스터 한 마리 생성
	bool TrySpawnMonster(TSubclassOf<APDMonsterCharacter> MonsterClass, ATriggerBox* Area);

protected:
	UPROPERTY(EditInstanceOnly, Category = "Spawn")
	TObjectPtr<UDataTable> WaveTable;

	UPROPERTY(EditInstanceOnly, Category = "Spawn")
	TMap<FName, TObjectPtr<ATriggerBox>> SpawnAreas;

private:
	UPROPERTY()
	TArray<FSubWaveData> ActiveSubWaves;

	FTimerHandle SpawnTimerHandle;

	int32 NextSubWaveIndex = 0;
	double WaveStartTime = 0.0;

	bool bSpawning = false;
};
