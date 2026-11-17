
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Core/MonsterSpawner/WaveData.h"
#include "Engine/DataTable.h"
#include "MonsterSpawner.generated.h"

class ATriggerBox;
class APDMonsterCharacter;

USTRUCT(BlueprintType)
struct FMonsterPoolConfigData : public FTableRowBase
{
	GENERATED_BODY()

	// 몬스터 클래스 설정
	UPROPERTY(EditAnywhere, Category = "Pool")
	TSubclassOf<APDMonsterCharacter> MonsterClass;

	// 몬스터 풀 배열에 미리 생성해둘 개수
	UPROPERTY(EditAnywhere, Category = "Pool", meta = (ClampMin = "0"))
	int32 InitialCount = 10;

	// 풀이 부족할 시에 몇 칸씩 늘릴지
	UPROPERTY(EditAnywhere, Category = "Pool", meta = (ClampMin = "1"))
	int32 GrowthCount = 5;
};


UCLASS()
class PROJECTDEFENSE_API AMonsterSpawner : public AActor
{
	GENERATED_BODY()

public:
	AMonsterSpawner();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

public:
	// 총 웨이브 수 반환
	int32 GetWaveCount() const;

public:
	// 서버 GameMode에서 호출: 웨이브 번호에 해당하는 웨이브 시작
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

public:
	// 사용이 끝난 몬스터를 몬스터 풀에 대기 상태로 돌려 놓기
	void ReleaseMonster(APDMonsterCharacter* Monster);

private:
	// 몬스터 풀 크기 확장
	void ExpandMonsterPool(TSubclassOf<APDMonsterCharacter> MonsterClass, int32 Count);

	// 몬스터 풀에서 몬스터 꺼내서 사용하기
	APDMonsterCharacter* AcquireMonster(TSubclassOf<APDMonsterCharacter> MonsterClass);

protected:
	// 웨이브 데이터 테이블
	UPROPERTY(EditInstanceOnly, Category = "Spawn")
	TObjectPtr<UDataTable> WaveTable;

	// 에디터에서 스폰 구역들을 원하는 이름과 함께 설정
	UPROPERTY(EditInstanceOnly, Category = "Spawn")
	TMap<FName, TObjectPtr<ATriggerBox>> SpawnAreas;

private:
	// 몬스터 풀
	TMap<UClass*, TArray<TWeakObjectPtr<APDMonsterCharacter>>> MonsterPool;

	// 풀 설정 데이터 테이블
	UPROPERTY(EditInstanceOnly, Category = "Spawn|Pool")
	TObjectPtr<UDataTable> MonsterPoolTable;

	// 풀 설정을 빠르게 찾기 위해 map에 저장
	TMap<UClass*, int32> PoolGrowthByClass;

	// 스폰을 위한 타이머
	FTimerHandle SpawnTimerHandle;

	// 현재 웨이브의 모든 서브 웨이브를 시간에 따라 정렬해서 보관
	UPROPERTY()
	TArray<FSubWaveData> ActiveSubWaves;

	// 몇 번째 인덱스의 서브 웨이브를 스폰할지
	int32 NextSubWaveIndex = 0;

	// 서버 기준 이번 웨이브가 시작된 시간
	double WaveStartTime = 0.0;

	// 이번 웨이브 스폰 중이면 true, 모든 스폰이 완료되면 false
	bool bSpawning = false;
};
