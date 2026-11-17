
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "PDGameStateBase.generated.h"

DECLARE_MULTICAST_DELEGATE(FOnCurrentGameStateChanged);
DECLARE_MULTICAST_DELEGATE(FOnGameResultChanged);
DECLARE_MULTICAST_DELEGATE(FOnRemainingTimeChanged);
DECLARE_MULTICAST_DELEGATE(FOnCurrentWaveChanged);
DECLARE_MULTICAST_DELEGATE(FOnTotalMonsterCountChanged);
DECLARE_MULTICAST_DELEGATE(FOnRemainingMonsterCountChanged);
DECLARE_MULTICAST_DELEGATE(FOnPlayerArrayChanged);
DECLARE_MULTICAST_DELEGATE(FOnMortarInstalled);

// 게임 진행 상태
UENUM(BlueprintType)
enum class EGameState : uint8
{
	None,
	Waiting,		// 대기
	Preparation,	// 정비
	Wave,			// 웨이브
	Finished		// 종료
};

// 게임 결과
UENUM(BlueprintType)
enum class EGameResult : uint8
{
	None,			// 미결정
	Victory,		// 승리
	Defeat			// 패배
};

UCLASS()
class PROJECTDEFENSE_API APDGameStateBase : public AGameStateBase
{
	GENERATED_BODY()

public:
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

public:
	UFUNCTION(BlueprintCallable)
	EGameState GetCurrentGameState() const { return CurrentGameState; }
	UFUNCTION(BlueprintCallable)
	EGameResult GetGameResult() const { return GameResult; }
	UFUNCTION(BlueprintCallable)
	int32 GetRemainingTime() const { return RemainingTime; }
	UFUNCTION(BlueprintCallable)
	int32 GetCurrentWave() const { return CurrentWave; }
	UFUNCTION(BlueprintCallable)
	int32 GetTotalMonsterCount() const { return TotalMonsterCount; }
	UFUNCTION(BlueprintCallable)
	int32 GetRemainingMonsterCount() const { return RemainingMonsterCount; }

	void SetCurrentGameState(EGameState NewGameState);
	void SetGameResult(EGameResult NewGameResult);
	void SetRemainingTime(int32 NewRemainingTime);
	void SetTotalMonsterCount(int32 NewTotalMonsterCount);
	void SetRemainingMonsterCount(int32 NewRemainingMonsterCount);
	void SetMortarInstall(bool InIsMortarInstalled);
	bool HasMortarInstalled() const;

	void AddCurrentWave();

	virtual void AddPlayerState(APlayerState* PlayerState) override;
	virtual void RemovePlayerState(APlayerState* PlayerState) override;

protected:
	UFUNCTION()
	void OnRep_CurrentGameState();
	UFUNCTION()
	void OnRep_GameResult();
	UFUNCTION()
	void OnRep_RemainingTime();
	UFUNCTION()
	void OnRep_CurrentWave();
	UFUNCTION()
	void OnRep_TotalMonsterCount();
	UFUNCTION()
	void OnRep_RemainingMonsterCount();
	UFUNCTION()
	void OnRep_MortarInstalled();

public:
	FOnCurrentGameStateChanged OnCurrentGameStateChanged;
	FOnGameResultChanged OnGameResultChanged;
	FOnRemainingTimeChanged OnRemainingTimeChanged;
	FOnCurrentWaveChanged OnCurrentWaveChanged;
	FOnTotalMonsterCountChanged OnTotalMonsterCountChanged;
	FOnRemainingMonsterCountChanged OnRemainingMonsterCountChanged;
	FOnPlayerArrayChanged OnPlayerArrayChanged;
	FOnMortarInstalled OnMortarInstalled;

protected:
	// 대기, 정비, 웨이브, 종료 등의 게임 상태
	UPROPERTY(ReplicatedUsing = OnRep_CurrentGameState)
	EGameState CurrentGameState = EGameState::Waiting;

	// 미결정, 승리, 패배 등의 게임 결과
	UPROPERTY(ReplicatedUsing = OnRep_GameResult)
	EGameResult GameResult = EGameResult::None;

	// 현재 게임 상태의 남은 시간
	UPROPERTY(ReplicatedUsing = OnRep_RemainingTime)
	int32 RemainingTime = 0;

	// 현재 웨이브
	UPROPERTY(ReplicatedUsing = OnRep_CurrentWave)
	int32 CurrentWave = 1;

	// 현재 웨이브의 총 몬스터 수
	UPROPERTY(ReplicatedUsing = OnRep_TotalMonsterCount)
	int32 TotalMonsterCount = 0;

	// 현재 웨이브의 남은 몬스터 수
	UPROPERTY(ReplicatedUsing = OnRep_RemainingMonsterCount)
	int32 RemainingMonsterCount = 0;

	// 박격포 설치 여부
	UPROPERTY(ReplicatedUsing = OnRep_MortarInstalled)
	bool bIsMortarInstalled = false;

};
