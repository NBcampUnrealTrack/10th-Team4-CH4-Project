
#include "Core/GameStateBase/PDGameStateBase.h"

#include "Net/UnrealNetwork.h"

void APDGameStateBase::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ThisClass, CurrentGameState);
	DOREPLIFETIME(ThisClass, GameResult);
	DOREPLIFETIME(ThisClass, RemainingTime);
	DOREPLIFETIME(ThisClass, CurrentWave);
	DOREPLIFETIME(ThisClass, RemainingMonsterCount);
	DOREPLIFETIME(ThisClass, TotalMonsterCount);
	DOREPLIFETIME(ThisClass, bIsMortarInstalled);
}

void APDGameStateBase::SetCurrentGameState(EGameState NewGameState)
{
	if (!HasAuthority())
	{
		return;
	}

	if (CurrentGameState == NewGameState)
	{
		return;
	}

	CurrentGameState = NewGameState;

	OnCurrentGameStateChanged.Broadcast();
}

void APDGameStateBase::SetGameResult(EGameResult NewGameResult)
{
	if (!HasAuthority())
	{
		return;
	}

	if (GameResult == NewGameResult)
	{
		return;
	}

	GameResult = NewGameResult;

	OnGameResultChanged.Broadcast();
}

void APDGameStateBase::SetRemainingTime(int32 NewRemainingTime)
{
	if (!HasAuthority())
	{
		return;
	}

	NewRemainingTime = FMath::Max(0, NewRemainingTime);

	if (RemainingTime == NewRemainingTime)
	{
		return;
	}

	RemainingTime = NewRemainingTime;

	OnRemainingTimeChanged.Broadcast();
}

void APDGameStateBase::SetTotalMonsterCount(int32 NewTotalMonsterCount)
{
	if (!HasAuthority())
	{
		return;
	}

	NewTotalMonsterCount = FMath::Max(0, NewTotalMonsterCount);

	if (TotalMonsterCount == NewTotalMonsterCount)
	{
		return;
	}

	TotalMonsterCount = NewTotalMonsterCount;

	OnTotalMonsterCountChanged.Broadcast();
}

void APDGameStateBase::AddCurrentWave()
{
	if (!HasAuthority())
	{
		return;
	}

	CurrentWave++;

	OnCurrentWaveChanged.Broadcast();
}

void APDGameStateBase::AddPlayerState(APlayerState* PlayerState)
{
	Super::AddPlayerState(PlayerState);

	OnPlayerArrayChanged.Broadcast();
}

void APDGameStateBase::RemovePlayerState(APlayerState* PlayerState)
{
	Super::RemovePlayerState(PlayerState);

	OnPlayerArrayChanged.Broadcast();
}

void APDGameStateBase::SetRemainingMonsterCount(int32 NewRemainingMonsterCount)
{
	if (!HasAuthority())
	{
		return;
	}

	NewRemainingMonsterCount = FMath::Max(0, NewRemainingMonsterCount);

	if (RemainingMonsterCount == NewRemainingMonsterCount)
	{
		return;
	}

	RemainingMonsterCount = NewRemainingMonsterCount;

	OnRemainingMonsterCountChanged.Broadcast();
}

void APDGameStateBase::SetMortarInstall(bool InIsMortarInstalled)
{
	if (!HasAuthority())
	{
		return;
	}

	if (bIsMortarInstalled == InIsMortarInstalled)
	{
		return;
	}

	bIsMortarInstalled = InIsMortarInstalled;

	OnMortarInstalled.Broadcast();
}

bool APDGameStateBase::HasMortarInstalled() const
{
	return bIsMortarInstalled;
}

void APDGameStateBase::OnRep_CurrentGameState()
{
	OnCurrentGameStateChanged.Broadcast();
}

void APDGameStateBase::OnRep_GameResult()
{
	OnGameResultChanged.Broadcast();
}

void APDGameStateBase::OnRep_RemainingTime()
{
	OnRemainingTimeChanged.Broadcast();
}

void APDGameStateBase::OnRep_CurrentWave()
{
	OnCurrentWaveChanged.Broadcast();
}

void APDGameStateBase::OnRep_TotalMonsterCount()
{
	OnTotalMonsterCountChanged.Broadcast();
}

void APDGameStateBase::OnRep_RemainingMonsterCount()
{
	OnRemainingMonsterCountChanged.Broadcast();
}

void APDGameStateBase::OnRep_MortarInstalled()
{
	OnMortarInstalled.Broadcast();
}
