
#include "Core/GameModeBase/PDGameModeBase.h"

#include "GameFramework/PlayerStart.h"
#include "GameFramework/PlayerController.h"
#include "TimerManager.h"
#include "EngineUtils.h"
#include "Core/GameStateBase/PDGameStateBase.h"
#include "Monster/Character/PDMonsterCharacter.h"
#include "Player/PlayerState/PDPlayerState.h"
#include "OnlineSubsystem.h"
#include "Interfaces/OnlineIdentityInterface.h"
#include "Core/MonsterSpawner/MonsterSpawner.h"

APDGameModeBase::APDGameModeBase()
{
	GameStateClass = APDGameStateBase::StaticClass();
}

void APDGameModeBase::PreLogin(const FString& Options, const FString& Address, const FUniqueNetIdRepl& UniqueId, FString& ErrorMessage)
{
	Super::PreLogin(Options, Address, UniqueId, ErrorMessage);

	if (!ErrorMessage.IsEmpty())
	{
		return;
	}

	const APDGameStateBase* GS = GetGameState<APDGameStateBase>();
	if (!IsValid(GS))
	{
		ErrorMessage = TEXT("게임 정보가 유효하지 않습니다.");
		return;
	}

	if (GS->GetCurrentGameState() != EGameState::Waiting)
	{
		ErrorMessage = TEXT("이미 게임이 시작되어 참가할 수 없습니다.");
		return;
	}

	if (ConnectedPlayers.Num() >= MaximumPlayerCount)
	{
		ErrorMessage = TEXT("방이 가득 찼습니다.");
		return;
	}
}

void APDGameModeBase::PostLogin(APlayerController* NewPlayer)
{
	Super::PostLogin(NewPlayer);

	if (!IsValid(NewPlayer))
	{
		return;
	}

	ConnectedPlayers.Add(NewPlayer);

	APDPlayerState* PDPlayerState = NewPlayer->GetPlayerState<APDPlayerState>();

	if (!PDPlayerState)
	{
		return;
	}

	// 기본 플레이어 이름 설정
	FString PlayerName = FString::Printf(TEXT("Player %d"), NextPlayerNumber++);

	// Steam 닉네임 조회
	IOnlineSubsystem* OnlineSubsystem = IOnlineSubsystem::Get();

	if (OnlineSubsystem)
	{
		IOnlineIdentityPtr Identity = OnlineSubsystem->GetIdentityInterface();
		const FUniqueNetIdRepl& UniqueId = PDPlayerState->GetUniqueId();

		if (Identity.IsValid() && UniqueId.IsValid())
		{
			const FString SteamNickname = Identity->GetPlayerNickname(*UniqueId);

			if (!SteamNickname.IsEmpty())
			{
				PlayerName = SteamNickname;
			}
		}
	}

	PDPlayerState->SetPlayerName(PlayerName);

	UpdateWaitingState();
}

void APDGameModeBase::Logout(AController* Exiting)
{
	if (APlayerController* PC = Cast<APlayerController>(Exiting))
	{
		ConnectedPlayers.Remove(PC);
	}

	Super::Logout(Exiting);

	UpdateWaitingState();
}

void APDGameModeBase::BeginPlay()
{
	Super::BeginPlay();

	APDGameStateBase* GS = GetGameState<APDGameStateBase>();
	if (IsValid(GS))
	{
		GS->SetCurrentGameState(EGameState::Waiting);
	}

	for (TActorIterator<AMonsterSpawner> It(GetWorld()); It; ++It)
	{
		if (IsValid(*It))
		{
			MonsterSpawner = *It;
		}
	}

	UpdateWaitingState();
}

AActor* APDGameModeBase::ChoosePlayerStart_Implementation(AController* Player)
{
	TArray<APlayerStart*> AvailablePlayerStarts;

	for (TActorIterator<APlayerStart> It(GetWorld()); It; ++It)
	{
		APlayerStart* PlayerStart = *It;

		AvailablePlayerStarts.Add(PlayerStart);
	}

	checkf(AvailablePlayerStarts.IsEmpty() == false, TEXT("There is no available PlayerStart."));

	const int32 RandomIndex = FMath::RandHelper(AvailablePlayerStarts.Num());
	return Cast<AActor>(AvailablePlayerStarts[RandomIndex]);
}

void APDGameModeBase::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorldTimerManager().ClearTimer(GameTimerHandle);

	if (IsValid(MonsterSpawner))
	{
		MonsterSpawner->StopSpawning();
	}

	Super::EndPlay(EndPlayReason);
}

void APDGameModeBase::RegisterMonster(AActor* Monster)
{
	if (!IsValid(Monster))
	{
		return;
	}

	APDGameStateBase* GS = GetGameState<APDGameStateBase>();
	if (!IsValid(GS))
	{
		return;
	}

	if (GS->GetCurrentGameState() != EGameState::Wave)
	{
		return;
	}

	LivingMonsters.Add(Monster);
}

void APDGameModeBase::NotifyWaveSpawningFinished()
{
	const APDGameStateBase* GS = GetGameState<APDGameStateBase>();

	if (!IsValid(GS) || GS->GetCurrentGameState() != EGameState::Wave)
	{
		return;
	}

	bAllMonstersSpawned = true;

	TryCompleteWave();
}

void APDGameModeBase::NotifyMonsterDied(AActor* Monster, APlayerController* Killer)
{
	if (!IsValid(Monster))
	{
		return;
	}

	APDGameStateBase* GS = GetGameState<APDGameStateBase>();
	if (!IsValid(GS) || GS->GetCurrentGameState() != EGameState::Wave)
	{
		return;
	}

	// 몬스터 수 갱신
	if (LivingMonsters.Remove(Monster) == 0)
	{
		return; // 이미 지워진 몬스터면 return
	}

	if (IsValid(Killer))
	{
		APDPlayerState* KillerState = Killer->GetPlayerState<APDPlayerState>();
		const APDMonsterCharacter* DeadMonster = Cast<APDMonsterCharacter>(Monster);

		if (IsValid(KillerState) && IsValid(DeadMonster))
		{
			KillerState->AddGold(DeadMonster->RollDropCoin());
		}
	}

	GS->SetRemainingMonsterCount(GS->GetRemainingMonsterCount() - 1);
	TryCompleteWave();
}

void APDGameModeBase::NotifyBunkerDestroyed()
{
	const APDGameStateBase* GS = GetGameState<APDGameStateBase>();

	// 벙커에 도달하면 게임 패배
	if (IsValid(GS) && GS->GetCurrentGameState() == EGameState::Wave)
	{
		FinishGame(false);
	}
}

void APDGameModeBase::UpdateWaitingState()
{
	APDGameStateBase* GS = GetGameState<APDGameStateBase>();
	if (!IsValid(GS))
	{
		return;
	}

	const int32 PlayerCount = ConnectedPlayers.Num();

	if (GS->GetCurrentGameState() != EGameState::Waiting)
	{
		return;
	}

	// 최소 인원 미만이면 다시 무한 대기
	if (PlayerCount < MinimumPlayerCount)
	{
		GetWorldTimerManager().ClearTimer(GameTimerHandle);

		bWaitingCountdownStarted = false;
		GS->SetRemainingTime(0);
		return;
	}

	if (!bWaitingCountdownStarted)
	{
		StartWaitingCountdown();
	}
}

void APDGameModeBase::StartWaitingCountdown()
{
	APDGameStateBase* GS = GetGameState<APDGameStateBase>();
	if (!IsValid(GS))
	{
		return;
	}

	bWaitingCountdownStarted = true;

	GS->SetRemainingTime(WaitingDuration);

	GetWorldTimerManager().SetTimer(GameTimerHandle, this, &APDGameModeBase::HandleWaitingTimer, 1.0f, true);
}

void APDGameModeBase::HandleWaitingTimer()
{
	APDGameStateBase* GS = GetGameState<APDGameStateBase>();
	if (!IsValid(GS))
	{
		GetWorldTimerManager().ClearTimer(GameTimerHandle);
		bWaitingCountdownStarted = false;
		return;
	}

	if (ConnectedPlayers.Num() < MinimumPlayerCount)
	{
		UpdateWaitingState();
		return;
	}

	GS->SetRemainingTime(GS->GetRemainingTime() - 1);

	if (GS->GetRemainingTime() <= 0)
	{
		StartPreparation();
	}
}

void APDGameModeBase::StartPreparation()
{
	APDGameStateBase* GS = GetGameState<APDGameStateBase>();

	if (!IsValid(GS))
	{
		return;
	}

	if (GS->GetCurrentGameState() != EGameState::Waiting &&
		GS->GetCurrentGameState() != EGameState::Wave)
	{
		return;
	}


	GetWorldTimerManager().ClearTimer(GameTimerHandle);

	bWaitingCountdownStarted = false;

	if (GS->GetCurrentGameState() == EGameState::Wave)
	{
		GS->AddCurrentWave();
	}

	GS->SetRemainingTime(PreparationDuration);
	GS->SetCurrentGameState(EGameState::Preparation);

	GetWorldTimerManager().SetTimer(GameTimerHandle, this, &APDGameModeBase::HandlePreparationTimer, 1.0f, true);
}

void APDGameModeBase::HandlePreparationTimer()
{
	APDGameStateBase* GS = GetGameState<APDGameStateBase>();
	if (!IsValid(GS))
	{
		GetWorldTimerManager().ClearTimer(GameTimerHandle);
		return;
	}

	GS->SetRemainingTime(GS->GetRemainingTime() - 1);

	if (GS->GetRemainingTime() <= 0)
	{
		StartWave();
	}
}

void APDGameModeBase::StartWave()
{
	APDGameStateBase* GS = GetGameState<APDGameStateBase>();

	if (!IsValid(GS) || GS->GetCurrentGameState() != EGameState::Preparation)
	{
		return;
	}

	GetWorldTimerManager().ClearTimer(GameTimerHandle);

	bAllMonstersSpawned = false;

	GS->SetRemainingTime(0);
	GS->SetCurrentGameState(EGameState::Wave);

	if (!IsValid(MonsterSpawner) || !MonsterSpawner->StartWave(GS->GetCurrentWave()))
	{
		UE_LOG(LogTemp, Error, TEXT("스포너 설정 오류"));

		// 잘못된 설정으로 진행할 수 없으면 게임 종료
		FinishGame(false);
	}
}

void APDGameModeBase::CompleteWave()
{
	APDGameStateBase* GS = GetGameState<APDGameStateBase>();

	if (!IsValid(GS) || GS->GetCurrentGameState() != EGameState::Wave)
	{
		return;
	}

	if (GS->GetCurrentWave() >= MonsterSpawner->GetWaveCount())
	{
		FinishGame(true);
		return;
	}

	StartPreparation();
}

void APDGameModeBase::FinishGame(bool bVictory)
{
	APDGameStateBase* GS = GetGameState<APDGameStateBase>();

	if (!IsValid(GS) || GS->GetCurrentGameState() != EGameState::Wave)
	{
		return;
	}

	GetWorldTimerManager().ClearTimer(GameTimerHandle);

	if (IsValid(MonsterSpawner))
	{
		MonsterSpawner->StopSpawning();
	}

	bWaitingCountdownStarted = false;

	GS->SetRemainingTime(0);
	GS->SetGameResult(bVictory ? EGameResult::Victory : EGameResult::Defeat);
	GS->SetCurrentGameState(EGameState::Finished);
}

void APDGameModeBase::TryCompleteWave()
{
	const APDGameStateBase* GS = GetGameState<APDGameStateBase>();

	if (!IsValid(GS) ||
		GS->GetCurrentGameState() != EGameState::Wave)
	{
		return;
	}

	// 예약된 생성 작업도 끝났고, 살아 있는 몬스터도 없어야 종료
	if (bAllMonstersSpawned && LivingMonsters.IsEmpty())
	{
		CompleteWave();
	}
}
