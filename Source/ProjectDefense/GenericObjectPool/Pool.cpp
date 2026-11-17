#include "Pool.h"
#include "JUtility.h"
#include "PoolConfigData.h"


void UPoolSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	
	LoadedPoolConfigTable = LoadPoolConfigTable();
}

void UPoolSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	
	if (!IsTargetLevel(InWorld))
	{
		return;
	}
	
	TArray<FPoolConfigData*> PoolConfigRows;
	LoadedPoolConfigTable->GetAllRows<FPoolConfigData>(TEXT("PoolSubsystem"), PoolConfigRows);
	
	for (const FPoolConfigData* Row : PoolConfigRows)
	{
		JASSERT(IsValid(Row->ActorClass.Get())
			, "ActorClass is not valid for pool %s"
			, *Row->ActorClass->GetDisplayNameText().ToString());
		
		JASSERT(!Pools.Contains(Row->ActorClass.Get())
			, "Duplicate pool entry for class %s"
			, *Row->ActorClass->GetDisplayNameText().ToString());
		
		Pools.Add(Row->ActorClass.Get());
		
		for (int32 i = 0; i < Row->InitialSize; ++i)
		{
			AActor* Actor = CreateNewOne(Row);
			
			HideActor(Actor);
			
			Pools[Row->ActorClass.Get()].Add(Actor);
		}
	}
}

AActor* UPoolSubsystem::Get(const TSubclassOf<AActor> InClass, FVector& InitPosition, FRotator& InitRotation)
{
	JASSERT_NULLPTR(Pools.Contains(InClass.Get())
		, "Pool with class %s does not exist"
		, *InClass->GetName());
	
	TArray<AActor*>& PoolArray = Pools[InClass.Get()];
	AActor* FoundActor = nullptr;
	if (PoolArray.Num() > 0)
	{
		FoundActor = PoolArray.Pop();
		// JLog("Pool with key %s has %d actors available, position: %s"
		// 	, *InClass->GetName()
		// 	, PoolArray.Num()
		// 	, *FoundActor->GetActorLocation().ToString());
	}
	else
	{
		// JLog("Pool with key %s is empty, creating new actor", *InClass->GetName());
		//
		TArray<FPoolConfigData*> PoolConfigRows;
		LoadedPoolConfigTable->GetAllRows(TEXT("PoolSubsystem"), PoolConfigRows);
		
		
		FPoolConfigData* Info = nullptr;
		for (FPoolConfigData* Row : PoolConfigRows)
		{
			if (Row->ActorClass.Get() == InClass.Get())
			{
				Info = Row;
				break;
			}
		}
		
		JASSERT_NULLPTR(Info != nullptr
			, "Pool with key %s does not exist"
			, *InClass->GetName());
		
		if (GeneratedCountMap[Info->ActorClass.Get()] >= Info->MaxSize)
		{
			JError("Pool with key %s has reached its maximum size of %d"
				, *InClass->GetName(), Info->MaxSize);
			return nullptr;
		}
		
		JASSERT_NULLPTR(Info != nullptr
			, "Pool with key %s does not exist"
			, *InClass->GetName());
		
		FoundActor = CreateNewOne(Info);
	}

	FoundActor->SetActorLocationAndRotation(InitPosition, InitRotation);
	ShowActor(FoundActor);
	PostGet(FoundActor);	
	
	return FoundActor;
}

void UPoolSubsystem::Return(AActor* Old)
{
 	JASSERT(IsValid(Old)
		, "Old is invalid");
	
	JASSERT(Pools[Old->GetClass()].Contains(Old) == false
		, "Old is already in the pool");

	Pools[Old->GetClass()].Push(Old);	

	// JLog("Returned actor %s to pool of class %s. Pool size is now %d"
	// 	, *Old->GetName(), *Old->GetClass()->GetName(), Pools[Old->GetClass()].Num());
	//
	HideActor(Old);
	PostReturn(Old);
}

AActor* UPoolSubsystem::CreateNewOne(const FPoolConfigData* Info)
{
	JASSERT_NULLPTR(IsValid(Info->ActorClass)
		, "ActorClass is not valid for pool %s"
		, *Info->ActorClass->GetDisplayNameText().ToString());
	
	AActor* Actor = GetWorld()->SpawnActor<AActor>(
		Info->ActorClass
		, FVector::ZeroVector
		, FRotator::ZeroRotator);
	
	JASSERT_NULLPTR(IsValid(Actor)
		, "Failed to spawn actor of class %s for pool %s"
		, *Info->ActorClass->GetName(), *Info->ActorClass->GetDisplayNameText().ToString());

	bool AlreadyExists = false;
	GeneratedMap.Emplace(Actor, &AlreadyExists);
	if (!GeneratedCountMap.Contains(Info->ActorClass.Get()))
	{
		GeneratedCountMap.Add(Info->ActorClass.Get(), 0);
	}
	
	GeneratedCountMap[Info->ActorClass.Get()]++;
	
	JASSERT_NULLPTR(!AlreadyExists
		, "Failed to spawn actor of class %s for pool %s"
		, *Info->ActorClass->GetName()
		, *Info->ActorClass->GetDisplayNameText().ToString());

	return Actor;
}

void UPoolSubsystem::HideActor(AActor* Actor)
{
	//JLog("Do Hide actor %s", *Actor->GetName());
	Actor->SetActorEnableCollision(false);
	Actor->SetActorTickEnabled(false);
	Actor->SetActorHiddenInGame(true);
	
	
	// JLog("Hide %s, Enabled=%d, Registered=%d",
	// 	*Actor->GetName(),
	// 	Actor->IsActorTickEnabled(),
	// 	Actor->PrimaryActorTick.IsTickFunctionRegistered());
}

void UPoolSubsystem::ShowActor(AActor* Actor)
{
	// JLog("Do Show actor %s", *Actor->GetName());
	Actor->SetActorTickEnabled(true);
	Actor->SetActorHiddenInGame(false);
	Actor->SetActorEnableCollision(true);
}

void UPoolSubsystem::PostGet(AActor* PopedActor)
{
	//nothing to do here, but can be overridden in derived classes
}

void UPoolSubsystem::PostReturn(AActor* ReturnedActor)
{
	//nothing to do here, but can be overridden in derived classes
}


TObjectPtr<UDataTable> UPoolSubsystem::LoadPoolConfigTable()
{
	// SAMPLE CODE!!
	// const UPoolConfig* PoolConfig = GetDefault<UPoolConfig>();
	// auto LoadedPoolConfigTable = PoolConfig->PoolConfigTable.LoadSynchronous();
	// JASSERT_NULLPTR(IsValid(LoadedPoolConfigTable)
	// 	, "Failed to load PoolConfigTable");
	//
	// return LoadedPoolConfigTable;
	
	
	return nullptr;
}

bool UPoolSubsystem::IsTargetLevel(UWorld& InWorld) const
{
	return true;
}
