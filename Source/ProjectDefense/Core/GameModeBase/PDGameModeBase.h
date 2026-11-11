
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "PDGameModeBase.generated.h"

class APDGameStateBase;
class AMonsterSpawner;

UCLASS()
class PROJECTDEFENSE_API APDGameModeBase : public AGameModeBase
{
	GENERATED_BODY()

public:
	APDGameModeBase();

protected:
	virtual void PreLogin(const FString& Options, const FString& Address, const FUniqueNetIdRepl& UniqueId, FString& ErrorMessage) override;
	virtual void PostLogin(APlayerController* NewPlayer) override;
	virtual void Logout(AController* Exiting) override;

	virtual void BeginPlay() override;
	virtual AActor* ChoosePlayerStart_Implementation(AController* Player) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

public:
	// 서버 스포너가 호출: 몬스터 스폰 시
	void RegisterMonster(AActor* Monster);

	// 서버 스포너가 호출: 이번 웨이브의 모든 생성 작업을 끝냈을 때
	void NotifyWaveSpawningFinished();

	// 서버 몬스터가 호출: 몬스터 사망 시
	void NotifyMonsterDied(AActor* Monster, APlayerController* Killer = nullptr);

	// 서버 벙커가 호출: 벙커에 몬스터 도달 시
	void NotifyBunkerDestroyed();

protected:
	// 최소 인원
	UPROPERTY(EditDefaultsOnly)
	int32 MinimumPlayerCount = 2;

	// 최대 인원
	UPROPERTY(EditDefaultsOnly)
	int32 MaximumPlayerCount = 4;

	// 대기 시간
	UPROPERTY(EditDefaultsOnly)
	int32 WaitingDuration = 60;

	// 정비 시간
	UPROPERTY(EditDefaultsOnly)
	int32 PreparationDuration = 20;

private:
	// 대기 상태 함수
	void UpdateWaitingState();
	void StartWaitingCountdown();
	void HandleWaitingTimer();

	// 정비 상태 함수
	void StartPreparation();
	void HandlePreparationTimer();

	// 웨이브 상태 함수
	void StartWave();
	void CompleteWave();

	// 종료 상태 함수
	void FinishGame(bool bVictory);

private:
	// 생성 완료 + 생존 몬스터 0인지 확인
	void TryCompleteWave();

private:
	UPROPERTY()
	TSet<TWeakObjectPtr<APlayerController>> ConnectedPlayers;

	UPROPERTY()
	TSet<TWeakObjectPtr<AActor>> LivingMonsters;

	UPROPERTY(Transient)
	TObjectPtr<AMonsterSpawner> MonsterSpawner;

	FTimerHandle GameTimerHandle;

	bool bWaitingCountdownStarted = false;
	bool bAllMonstersSpawned = false;

	int32 NextPlayerNumber = 1;
};
