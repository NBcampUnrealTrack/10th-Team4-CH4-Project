
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "PDGameStateBase.generated.h"

// 게임 진행 상태
UENUM()
enum class EGameState : uint8
{
	None,
	Waiting,		// 대기
	Maintenance,	// 정비
	Wave,			// 웨이브
	Finished		// 종료
};

// 게임 결과
UENUM()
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


protected:
	// 대기, 정비, 웨이브, 종료 등의 게임 상태
	UPROPERTY(Replicated)
	EGameState CurrentGameState = EGameState::Waiting;

	// 미결정, 승리, 패배 등의 게임 결과
	UPROPERTY(Replicated)
	EGameResult GameResult = EGameResult::None;

	// 현재 게임 상태의 남은 시간
	UPROPERTY(Replicated)
	int32 RemainingTime = 0;

	// 현재 웨이브
	UPROPERTY(Replicated)
	int32 CurrentWave = 1;

	// 현재 웨이브의 남은 몬스터 수
	UPROPERTY(Replicated)
	int32 RemainingMonsterCount = 0;

};
