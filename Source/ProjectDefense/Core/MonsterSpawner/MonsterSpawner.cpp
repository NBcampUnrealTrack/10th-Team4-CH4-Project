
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

void AMonsterSpawner::BeginPlay()
{
	Super::BeginPlay();

	if (!HasAuthority())
	{
		return;
	}

	if (MonsterPoolTable)
	{
		// 데이터 테이블 가져오기
		TArray<FMonsterPoolConfigData*> Rows;
		MonsterPoolTable->GetAllRows<FMonsterPoolConfigData>(TEXT("AMonsterSpawner::BeginPlay"), Rows);

		// 각 행을 돌면서 초기 개수만큼 풀에 몬스터 할당
		for (const FMonsterPoolConfigData* Row : Rows)
		{
			if (!Row || !Row->MonsterClass)
			{
				continue;
			}

			UClass* MonsterClass = Row->MonsterClass.Get();
			if (PoolGrowthByClass.Contains(MonsterClass))
			{
				UE_LOG(LogTemp, Warning, TEXT("몬스터 풀 설정 중복: %s"), *GetNameSafe(MonsterClass));
				continue;
			}

			PoolGrowthByClass.Add(MonsterClass, FMath::Max(1, Row->GrowthCount));

			// 초기 개수만큼 할당
			ExpandMonsterPool(Row->MonsterClass, Row->InitialCount);
		}
	}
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

	// 웨이브 번호에 해당하는 웨이브 정보 가져오기
	const FName RowName(*FString::Printf(TEXT("Wave_%d"), WaveNumber));
	const FWaveData* WaveData = WaveTable->FindRow<FWaveData>(RowName, TEXT("MonsterSpawner"));

	// 웨이브 정보가 올바른지 검사
	if (!WaveData || !ValidateWaveData(*WaveData))
	{
		return false;
	}

	// GameState에 이번 웨이브의 몬스터 마리수 초기화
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

	// 현재 웨이브의 모든 서브 웨이브를 ActiveSubWaves에 저장한 뒤에 스폰 시간에 따라 정렬
	ActiveSubWaves = WaveData->SubWaves;
	ActiveSubWaves.StableSort([](const FSubWaveData& A, const FSubWaveData& B) { return A.SpawnTime < B.SpawnTime; });

	// 스폰에 필요한 정보들 초기화
	NextSubWaveIndex = 0;
	WaveStartTime = GetWorld()->GetTimeSeconds();
	bSpawning = true;

	// 지금 실행할 서브 웨이브 확인 및 스폰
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
			if (Group.SpawnAreaNames.IsEmpty())
			{
				return false;
			}

			for (const FName& SpawnAreaName : Group.SpawnAreaNames)
			{
				// Area 정보가 올바른지 검사		
				ATriggerBox* Area = SpawnAreas.FindRef(SpawnAreaName);

				if (!IsValid(Area))
				{
					return false;
				}
			}

			// 몬스터 클래스가 존재하고 스폰 수가 올바른지 검사
			if (Group.MonsterClasses.IsEmpty() || Group.SpawnCount < 0)
			{
				return false;
			}

			// 몬스터 클래스들이 유효한지, 추상 클래스가 아닌지 검사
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
		// 다음 웨이브의 스폰 시간과, 웨이브 경과 시간을 비교
		const FSubWaveData& SubWave = ActiveSubWaves[NextSubWaveIndex];
		const float ElapsedTime = GetWorld()->GetTimeSeconds() - WaveStartTime;
		const float Delay = SubWave.SpawnTime - ElapsedTime;

		// 아직 스폰 시간이 Delay 초 남았으면 타이머 걸어두고 return
		if (Delay > 0.0)
		{
			GetWorldTimerManager().SetTimer(SpawnTimerHandle, this, &AMonsterSpawner::SpawnDueSubWaves, FMath::Max(Delay, 0.001f), false);
			return;
		}

		// 현재 소환해야 하는 NextSubWaveIndex의 몬스터 그룹을 모두 스폰
		for (const FMonsterSpawnData& Group : SubWave.SpawnGroups)
		{
			SpawnGroup(Group);

			if (!bSpawning)
			{
				return;
			}
		}

		++NextSubWaveIndex;
	}

	// 위에서 return되지 않았다면 모든 웨이브가 끝난 것이므로 GameMode에 스폰이 끝났음을 알림
	StopSpawning();
	PDGameMode->NotifyWaveSpawningFinished();
}

void AMonsterSpawner::SpawnGroup(const FMonsterSpawnData& Group)
{
	// SpawnCount마리 만큼 몬스터 스폰
	for (int32 Index = 0; Index < Group.SpawnCount && bSpawning; ++Index)
	{
		// 스폰할 구역 이름 중 하나 랜덤으로 고르기
		const int32 AreaIndex = FMath::RandRange(0, Group.SpawnAreaNames.Num() - 1);

		// 랜덤으로 고른 이름에 해당하는 Trigger Box 가져오기
		const TObjectPtr<ATriggerBox>* Area = SpawnAreas.Find(Group.SpawnAreaNames[AreaIndex]);

		if (!Area || !IsValid(Area->Get()))
		{
			continue;
		}

		// 여러 MonsterClass 중에서 하나의 몬스터 클래스를 선택해서 랜덤 스폰
		const int32 ClassIndex = FMath::RandRange(0, Group.MonsterClasses.Num() - 1);

		const TSubclassOf<APDMonsterCharacter> MonsterClass = Group.MonsterClasses[ClassIndex];

		// 몬스터 스폰 시도 (실패할 것을 대비해서 10회 시도)
		for (int32 Attempt = 0; Attempt < 10; ++Attempt)
		{
			if (TrySpawnMonster(MonsterClass, Area->Get()))
			{
				break;
			}
		}
	}
}

bool AMonsterSpawner::TrySpawnMonster(TSubclassOf<APDMonsterCharacter> MonsterClass, ATriggerBox* Area)
{
	// 몬스터 클래스나 구역이 올바르지 않으면 return
	if (!MonsterClass || !IsValid(Area))
	{
		return false;
	}

	APDGameModeBase* PDGameMode = GetWorld()->GetAuthGameMode<APDGameModeBase>();
	if (!IsValid(PDGameMode))
	{
		return false;
	}

	// 스폰 구역의 실제 범위에 해당하는 BoxComponent 가져오기 (아래에서 크기를 계산하고 위함)
	const UBoxComponent* Box = Cast<UBoxComponent>(Area->GetCollisionComponent());

	// NavMesh 위의 위치를 찾기 위해 네비게이션 시스템 가져오기
	UNavigationSystemV1* NavSystem = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());

	if (!Box || !NavSystem)
	{
		return false;
	}

	// 몬스터의 크기를 위해 Capsule Component 가져오기
	const APDMonsterCharacter* DefaultMonster = MonsterClass->GetDefaultObject<APDMonsterCharacter>();
	const UCapsuleComponent* Capsule = DefaultMonster->GetCapsuleComponent();

	// 스폰 구역의 길이의 절반값과 위치값 가져오기
	const FVector BoxExtent = Box->GetUnscaledBoxExtent();
	const FTransform BoxTransform = Box->GetComponentTransform();

	// 스폰 구역의 X/Y 범위에서 무작위 위치 선택
	const FVector LocalPoint(FMath::FRandRange(-BoxExtent.X, BoxExtent.X), FMath::FRandRange(-BoxExtent.Y, BoxExtent.Y), 0.0f);

	// 무작위 위치를 월드 좌표계로 변환
	const FVector WorldPoint = BoxTransform.TransformPosition(LocalPoint);

	// 월드 좌표계로 얻은 위치 근처에서 NavMesh가 존재하는 지점을 찾기
	FNavLocation NavPoint;
	if (!NavSystem->ProjectPointToNavigation(WorldPoint, NavPoint, FVector(100.0f, 100.0f, 1000.0f)))
	{
		return false;
	}

	// 투영된 지점이 원래 박스 바깥이면 재시도를 위해 return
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

	// 몬스터 풀에서 대기 상태 중인 몬스터 하나 꺼내오기
	APDMonsterCharacter* Monster = AcquireMonster(MonsterClass);

	// 꺼내올 수 없으면 몬스터 풀 크기 확장
	if (!Monster)
	{
		const int32* GrowthCount = PoolGrowthByClass.Find(MonsterClass.Get());
		ExpandMonsterPool(MonsterClass, GrowthCount ? *GrowthCount : 10);
		Monster = AcquireMonster(MonsterClass);

		// 그래도 꺼내오지 못한다면 문제가 있는 것이므로 실패 반환
		if (!Monster)
		{
			return false;
		}
	}

	// 몬스터 풀에서 대기 중이던 몬스터를 스폰 가능하게 준비
	Monster->PrepareForReuse(SpawnTransform);

	// 현재 살아 있는 몬스터라고 등록하고 실제로 스폰
	PDGameMode->RegisterMonster(Monster);
	Monster->ActivateFromPool();

	return true;
}

void AMonsterSpawner::ReleaseMonster(APDMonsterCharacter* Monster)
{
	if (!HasAuthority() || !IsValid(Monster))
	{
		return;
	}

	// 사용을 마친 몬스터를 몬스터 풀(대기 중 배열)에 등록
	MonsterPool.FindOrAdd(Monster->GetClass()).AddUnique(Monster);
}

void AMonsterSpawner::ExpandMonsterPool(TSubclassOf<APDMonsterCharacter> MonsterClass, int32 Count)
{
	// 잘못된 인자는 return
	if (!MonsterClass || MonsterClass->HasAnyClassFlags(CLASS_Abstract) || Count <= 0)
	{
		return;
	}

	const FTransform PoolTransform = GetActorTransform();

	// 몬스터 풀에 Count 만큼 몬스터를 등록
	for (int32 Index = 0; Index < Count; ++Index)
	{
		APDMonsterCharacter* Monster = GetWorld()->SpawnActorDeferred<APDMonsterCharacter>(MonsterClass, PoolTransform, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);

		if (!IsValid(Monster))
		{
			continue;
		}

		Monster->InitializeForPool(this);
		Monster->FinishSpawning(PoolTransform);

		// 몬스터 풀에 등록된 몬스터는 대기 상태로 존재하게 설정
		if (IsValid(Monster))
		{
			Monster->DeactivateForPool();
			ReleaseMonster(Monster);
		}
	}
}

APDMonsterCharacter* AMonsterSpawner::AcquireMonster(TSubclassOf<APDMonsterCharacter> MonsterClass)
{
	// 몬스터 풀에서 MonsterClass에 해당하는 배열 찾기
	auto* InactiveMonsters = MonsterPool.Find(MonsterClass.Get());
	if (!InactiveMonsters)
	{
		return nullptr;
	}

	while (!InactiveMonsters->IsEmpty())
	{
		// 몬스터 풀에서 하나를 꺼내와서 반환
		const TWeakObjectPtr<APDMonsterCharacter> Entry = InactiveMonsters->Pop();

		if (APDMonsterCharacter* Monster = Entry.Get())
		{
			return Monster;
		}
	}

	// 몬스터 풀을 모두 사용해서 반환할 대기 중인 몬스터가 없으면 nullptr
	return nullptr;
}

