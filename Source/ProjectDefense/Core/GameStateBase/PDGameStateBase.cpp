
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
}
