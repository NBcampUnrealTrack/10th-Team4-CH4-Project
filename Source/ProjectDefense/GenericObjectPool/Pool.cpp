#include "Pool.h"
#include "JUtility.h"


// Sets default values
APool::APool()
{
	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;
}

AActor* APool::Get(const TSubclassOf<AActor> InClass)
{
	JASSERT_NULLPTR(Pools.Contains(InClass.Get())
		, "Pool with class %s does not exist"
		, *InClass->GetName());
	
	TArray<AActor*>& PoolArray = Pools[InClass.Get()];
	AActor* FoundActor = nullptr;
	if (PoolArray.Num() > 0)
	{
		FoundActor = PoolArray.Pop();
	}
	else
	{
		JLog("Pool with key %s is empty, creating new actor", *InClass->GetName());
		
		const FPoolInfo* Info = PoolInfos.FindByPredicate([&](const FPoolInfo& PoolInfo)
			{
				return PoolInfo.ActorClass.Get() == InClass;
			});
		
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
		
		FoundActor = CreateNewOne(*Info);
	}
	
	ShowActor(FoundActor);
	
	return FoundActor;
}

void APool::Return(AActor* Old)
{
	JASSERT(IsValid(Old)
		, "Old is invalid");
	
	JASSERT(Pools[Old->GetClass()].Contains(Old) == false
		, "Old is already in the pool");

	HideActor(Old);
	
	Pools[Old->GetClass()].Add(Old);	
}

AActor* APool::CreateNewOne(const FPoolInfo& Info)
{
	JASSERT_NULLPTR(IsValid(Info.ActorClass)
		, "ActorClass is not valid for pool %s"
		, *Info.ActorClass->GetDisplayNameText().ToString());
	
	AActor* Actor = GetWorld()->SpawnActor<AActor>(
		Info.ActorClass
		, FVector::ZeroVector
		, FRotator::ZeroRotator);
	
	JASSERT_NULLPTR(IsValid(Actor)
		, "Failed to spawn actor of class %s for pool %s"
		, *Info.ActorClass->GetName(), *Info.ActorClass->GetDisplayNameText().ToString());

	bool AlreadyExists = false;
	GeneratedMap.Emplace(Actor, &AlreadyExists);
	if (!GeneratedCountMap.Contains(Info.ActorClass.Get()))
	{
		GeneratedCountMap.Add(Info.ActorClass.Get(), 0);
	}
	
	GeneratedCountMap[Info.ActorClass.Get()]++;
	
	JASSERT_NULLPTR(!AlreadyExists
		, "Failed to spawn actor of class %s for pool %s"
		, *Info.ActorClass->GetName()
		, *Info.ActorClass->GetDisplayNameText().ToString());

	return Actor;
}

void APool::HideActor(AActor* Actor)
{
	Actor->SetActorEnableCollision(false);
	Actor->SetActorTickEnabled(false);
	Actor->SetActorHiddenInGame(true);
}

void APool::ShowActor(AActor* Actor)
{
	Actor->SetActorEnableCollision(true);
	Actor->SetActorTickEnabled(true);
	Actor->SetActorHiddenInGame(false);
}

void APool::PostGet(AActor* PopedActor)
{
	//nothing to do here, but can be overridden in derived classes
}

void APool::PostReturn(AActor* ReturnedActor)
{
	//nothing to do here, but can be overridden in derived classes
}

// Called when the game starts or when spawned
void APool::BeginPlay()
{
	Super::BeginPlay();

	Pools.Empty();
	GeneratedMap.Empty();
	GeneratedCountMap.Empty();
	
	for (const FPoolInfo& Info : PoolInfos)
	{
		Pools.Add(Info.ActorClass.Get());
		
		for (int32 i = 0; i < Info.InitialSize; ++i)
		{
			AActor* Actor = CreateNewOne(Info);
			
			Pools[Info.ActorClass.Get()].Add(Actor);
		}
	}
}