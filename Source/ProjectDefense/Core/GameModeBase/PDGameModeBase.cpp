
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
		ErrorMessage = TEXT("GameState is not valid");
		return;
	}

	if (GS->GetCurrentGameState() != EGameState::Waiting)
	{
		ErrorMessage = TEXT("Game already started");
		return;
	}

	if (ConnectedPlayers.Num() >= MaximumPlayerCount)
	{
		ErrorMessage = TEXT("Room Full");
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
	if (!IsValid(GS))
	{
		GS->SetCurrentGameState(EGameState::Waiting);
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

	if (GS->GetCurrentGameState() != EGameState::Waiting &&
		GS->GetCurrentGameState() != EGameState::Preparation)
	{
		return;
	}

	LivingMonsters.Add(Monster);

	GS->SetRemainingMonsterCount(LivingMonsters.Num());
}

void APDGameModeBase::NotifyMonsterDied(AActor* Monster)
{
	if (!IsValid(Monster))
	{
		return;
	}

	APDGameStateBase* GS = GetGameState<APDGameStateBase>();
	if (!IsValid(GS) || GS->GetCurrentGameState() == EGameState::Finished)
	{
		return;
	}

	// 몬스터 수 갱신
	if (LivingMonsters.Remove(Monster) == 0)
	{
		return; // 이미 지워진 몬스터면 return
	}

	GS->SetRemainingMonsterCount(LivingMonsters.Num());


	// 몬스터가 모두 죽으면 승리
	if (GS->GetCurrentGameState() == EGameState::Wave && LivingMonsters.IsEmpty())
	{
		CompleteWave();
	}
}

void APDGameModeBase::NotifyBunkerReached()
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

	if (GS->GetCurrentGameState() == EGameState::Waiting) // 첫 웨이브 일 때
	{
		// 임시 코드: 맵에 미리 배치된 몬스터 등록
		for (TActorIterator<APDMonsterCharacter> It(GetWorld()); It; ++It)
		{
			RegisterMonster(*It);
		}

		GS->SetTotalMonsterCount(LivingMonsters.Num());
		// ------------------------------------
	}
	else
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

	GS->SetRemainingTime(0);
	GS->SetRemainingMonsterCount(LivingMonsters.Num());
	GS->SetCurrentGameState(EGameState::Wave);

	if (LivingMonsters.IsEmpty())
	{
		UE_LOG(LogTemp, Warning, TEXT("Wave Start, but no Monster"));
		CompleteWave();
	}
}

void APDGameModeBase::CompleteWave()
{
	APDGameStateBase* GS = GetGameState<APDGameStateBase>();

	if (!IsValid(GS) || GS->GetCurrentGameState() != EGameState::Wave)
	{
		return;
	}

	if (GS->GetCurrentWave() >= MaxWaveCount)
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

	bWaitingCountdownStarted = false;

	GS->SetRemainingTime(0);
	GS->SetGameResult(bVictory ? EGameResult::Victory : EGameResult::Defeat);
	GS->SetCurrentGameState(EGameState::Finished);
}
