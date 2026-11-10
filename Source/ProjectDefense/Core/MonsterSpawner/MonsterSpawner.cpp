
#include "MonsterSpawner.h"

#include "Components/SceneComponent.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"

#include "Engine/TriggerBox.h"
#include "Engine/World.h"
#include "NavigationSystem.h"
#include "TimerManager.h"

#include "Core/GameModeBase/PDGameModeBase.h"
#include "Core/GameStateBase/PDGameStateBase.h"
#include "Monster/Character/PDMonsterCharacter.h"


AMonsterSpawner::AMonsterSpawner()
{
	PrimaryActorTick.bCanEverTick = false;

	bReplicates = false;

	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

void AMonsterSpawner::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	StopSpawning();

	Super::EndPlay(EndPlayReason);
}

int32 AMonsterSpawner::GetWaveCount() const
{
	return IsValid(WaveTable) ? WaveTable->GetRowNames().Num() : 0;
}

bool AMonsterSpawner::StartWave(int32 WaveNumber)
{
	if (!HasAuthority())
	{
		return false;
	}

	if (bSpawning)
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

	// 웨이브 정보가 올바른지 검사
	if (!WaveData || !ValidateWaveData(*WaveData))
	{
		return false;
	}

	// 이번 웨이브의 몬스터 총 마리수 지정
	APDGameStateBase* PDGameState = GetWorld()->GetGameState<APDGameStateBase>();
	if (IsValid(PDGameState))
	{
		int32 TotalMonsterCount = 0;
		for (const FSubWaveData& SubWave : WaveData->SubWaves)
		{
			for (const FMonsterSpawnData& Group : SubWave.SpawnGroups)
			{
				TotalMonsterCount += Group.SpawnCount;
			}
		}
		PDGameState->SetTotalMonsterCount(TotalMonsterCount);
		PDGameState->SetRemainingMonsterCount(TotalMonsterCount);
	}


	ActiveSubWaves = WaveData->SubWaves;
	ActiveSubWaves.StableSort([](const FSubWaveData& A, const FSubWaveData& B) { return A.SpawnTime < B.SpawnTime; });

	NextSubWaveIndex = 0;
	WaveStartTime = GetWorld()->GetTimeSeconds();
	bSpawning = true;

	// 0초 서브 웨이브는 즉시 실행
	SpawnDueSubWaves();

	return true;
}

void AMonsterSpawner::StopSpawning()
{
	bSpawning = false;

	GetWorldTimerManager().ClearTimer(SpawnTimerHandle);

	ActiveSubWaves.Reset();
	NextSubWaveIndex = 0;
}

bool AMonsterSpawner::ValidateWaveData(const FWaveData& WaveData) const
{
	for (const FSubWaveData& SubWave : WaveData.SubWaves)
	{
		for (const FMonsterSpawnData& Group : SubWave.SpawnGroups)
		{
			ATriggerBox* Area = SpawnAreas.FindRef(Group.SpawnAreaName);

			if (!IsValid(Area))
			{
				return false;
			}

			if (Group.MonsterClasses.IsEmpty() || Group.SpawnCount < 1)
			{
				return false;
			}

			for (TSubclassOf<APDMonsterCharacter> MonsterClass : Group.MonsterClasses)
			{
				if (!MonsterClass || MonsterClass->HasAnyClassFlags(CLASS_Abstract))
				{
					return false;
				}
			}
		}
	}

	return true;
}

void AMonsterSpawner::SpawnDueSubWaves()
{
	if (!HasAuthority() || !bSpawning)
	{
		return;
	}

	APDGameModeBase* PDGameMode = GetWorld()->GetAuthGameMode<APDGameModeBase>();
	if (!IsValid(PDGameMode))
	{
		StopSpawning();
		return;
	}

	while (ActiveSubWaves.IsValidIndex(NextSubWaveIndex))
	{
		const FSubWaveData& NextSubWave = ActiveSubWaves[NextSubWaveIndex];
		const float ElapsedTime = GetWorld()->GetTimeSeconds() - WaveStartTime;
		const float Delay = NextSubWave.SpawnTime - ElapsedTime;

		if (Delay > 0.0)
		{
			GetWorldTimerManager().SetTimer(SpawnTimerHandle, this, &AMonsterSpawner::SpawnDueSubWaves, FMath::Max(Delay, 0.001f), false);
			return;
		}

		const FSubWaveData SubWave = NextSubWave;
		++NextSubWaveIndex;

		for (const FMonsterSpawnData& Group : SubWave.SpawnGroups)
		{
			SpawnGroup(Group);

			if (!bSpawning)
			{
				return;
			}
		}
	}

	StopSpawning();
	PDGameMode->NotifyWaveSpawningFinished();
}

void AMonsterSpawner::SpawnGroup(const FMonsterSpawnData& Group)
{
	const TObjectPtr<ATriggerBox>* FoundArea = SpawnAreas.Find(Group.SpawnAreaName);

	if (!FoundArea || !IsValid(FoundArea->Get()))
	{
		return;
	}

	for (int32 Index = 0; Index < Group.SpawnCount && bSpawning; ++Index)
	{
		const int32 ClassIndex = FMath::RandRange(0, Group.MonsterClasses.Num() - 1);

		const TSubclassOf<APDMonsterCharacter> MonsterClass = Group.MonsterClasses[ClassIndex];

		for (int32 Attempt = 0; Attempt < 10; ++Attempt)
		{
			if (TrySpawnMonster(MonsterClass, FoundArea->Get()))
			{
				break;
			}
		}
	}
}

bool AMonsterSpawner::TrySpawnMonster(TSubclassOf<APDMonsterCharacter> MonsterClass, ATriggerBox* Area)
{
	if (!MonsterClass || !IsValid(Area))
	{
		return false;
	}

	APDGameModeBase* PDGameMode = GetWorld()->GetAuthGameMode<APDGameModeBase>();
	if (!IsValid(PDGameMode))
	{
		return false;
	}

	const UBoxComponent* Box = Cast<UBoxComponent>(Area->GetCollisionComponent());

	UNavigationSystemV1* NavSystem = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());

	if (!Box || !NavSystem)
	{
		return false;
	}

	const APDMonsterCharacter* DefaultMonster = MonsterClass->GetDefaultObject<APDMonsterCharacter>();

	const UCapsuleComponent* Capsule = DefaultMonster->GetCapsuleComponent();

	const FVector BoxExtent = Box->GetUnscaledBoxExtent();
	const FTransform BoxTransform = Box->GetComponentTransform();

	// 수평인 박스의 X/Y 범위에서 무작위 위치 선택
	const FVector LocalPoint(FMath::FRandRange(-BoxExtent.X, BoxExtent.X), FMath::FRandRange(-BoxExtent.Y, BoxExtent.Y), 0.0f);

	const FVector SamplePoint = BoxTransform.TransformPosition(LocalPoint);

	// 근처 NavMesh 위의 지면 위치로 투영
	FNavLocation NavPoint;

	if (!NavSystem->ProjectPointToNavigation(SamplePoint, NavPoint, FVector(100.0f, 100.0f, 1000.0f)))
	{
		return false;
	}

	// 투영된 지점이 원래 박스 바깥이면 재시도
	const FVector LocalNavPoint = BoxTransform.InverseTransformPosition(NavPoint.Location);

	if (FMath::Abs(LocalNavPoint.X) > BoxExtent.X ||
		FMath::Abs(LocalNavPoint.Y) > BoxExtent.Y ||
		FMath::Abs(LocalNavPoint.Z) > BoxExtent.Z)
	{
		return false;
	}

	// 캐릭터 원점은 캡슐 중심이므로 반높이만큼 위에 배치
	const FVector SpawnLocation = NavPoint.Location + FVector(0.0f, 0.0f, Capsule->GetScaledCapsuleHalfHeight() + 2.0f);

	FCollisionQueryParams QueryParams;
	QueryParams.AddIgnoredActor(this);
	QueryParams.AddIgnoredActor(Area);

	// 몬스터 캡슐이 들어갈 공간인지 검사
	const bool bBlocked = GetWorld()->OverlapBlockingTestByProfile(SpawnLocation, FQuat::Identity, Capsule->GetCollisionProfileName(),
		FCollisionShape::MakeCapsule(Capsule->GetScaledCapsuleRadius(), Capsule->GetScaledCapsuleHalfHeight()), QueryParams);

	if (bBlocked)
	{
		return false;
	}

	const FTransform SpawnTransform(FRotator(0.0f, FMath::FRandRange(0.0f, 360.0f), 0.0f), SpawnLocation);

	APDMonsterCharacter* Monster = GetWorld()->SpawnActorDeferred<APDMonsterCharacter>(MonsterClass, SpawnTransform, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::DontSpawnIfColliding);

	if (!IsValid(Monster))
	{
		return false;
	}

	Monster->SetReplicates(true);
	Monster->SetReplicateMovement(true);

	// BeginPlay와 초기 Overlap 전에 생존 목록에 먼저 등록
	PDGameMode->RegisterMonster(Monster);
	Monster->FinishSpawning(SpawnTransform);

	if (!IsValid(Monster))
	{
		PDGameMode->NotifyMonsterDied(Monster);
		return false;
	}

	return true;
}

