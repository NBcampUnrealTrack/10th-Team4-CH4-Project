
#include "MonsterSpawner.h"

#include "Components/SceneComponent.h"
#include "Engine/TriggerBox.h"
#include "Engine/World.h"
#include "NavigationSystem.h"
#include "TimerManager.h"

#include "Core/GameModeBase/PDGameModeBase.h"



AMonsterSpawner::AMonsterSpawner()
{
	PrimaryActorTick.bCanEverTick = false;

	bReplicates = false;

	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

bool AMonsterSpawner::StartWave(int32 WaveNumber)
{
	if (!HasAuthority())
	{
		return false;
	}

	if (!IsValid(WaveTable) || WaveNumber < 1)
	{
		return false;
	}

	APDGameModeBase* PDGameMode = GetWorld()->GetAuthGameMode<APDGameModeBase>();
	if (!IsValid(PDGameMode))
	{
		return false;
	}

	const FName RowName(*FString::Printf(TEXT("Wave_%d"), WaveNumber));
	const FWaveData* WaveData = WaveTable->FindRow<FWaveData>(RowName, TEXT("MonsterSpawner"));

	if (!WaveData)
	{
		return false;
	}

	for (const FSubWaveData& SubWave : WaveData->SubWaves)
	{

	}



	return true;
}

void AMonsterSpawner::StopSpawning()
{
}

