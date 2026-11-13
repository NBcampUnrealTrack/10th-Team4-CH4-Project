// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "JUtility.h"
#include "GameFramework/Actor.h"
#include "Pool.generated.h"

class IPoolObject;

USTRUCT(BlueprintType)
struct FPoolInfo
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TSubclassOf<AActor> ActorClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 InitialSize = 10;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 MaxSize = 10000;
};

template <typename T>
concept ActorSubclass = std::derived_from<T, AActor>;

UCLASS()
class PROJECTDEFENSE_API APool : public AActor
{
	GENERATED_BODY()

public:
	// Sets default values for this actor's properties
	APool();
	
	AActor* Get(TSubclassOf<AActor> Class);
	
	template<typename T> 
	requires ActorSubclass<T>
	T* Get(const TSubclassOf<T>& Class )
	{
		AActor* FoundActor = Cast<T>(GetOne(Class));
		JASSERT_NULLPTR(IsValid(FoundActor)
			, "Failed to get actor of class %s from pool"
			, *Class->GetName());
		
		return FoundActor;
	}
	
	void Return(AActor* Actor);
	
	AActor* CreateNewOne(const FPoolInfo& Info);
	
	void HideActor(AActor* Actor);
	void ShowActor(AActor* Actor);
	
	virtual void PostGet(AActor* PopedActor);
	virtual void PostReturn(AActor* ReturnedActor);
	
protected:
	virtual void BeginPlay() override;
	
protected:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "=== Pool ===")
	TArray<FPoolInfo> PoolInfos;
	
	//TODO: 뭔가 GeneratedMap과 GeneratedCountMap이 따로 있는 것이 맘에 안듬
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "=== Pool ===")
	TSet<AActor*> GeneratedMap;
	TMap<UClass*, int32> GeneratedCountMap;
	
	TMap<UClass*, TArray<AActor*>> Pools;	
};
