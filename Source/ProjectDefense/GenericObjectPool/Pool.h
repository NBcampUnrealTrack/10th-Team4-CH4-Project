// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "JUtility.h"
#include "GameFramework/Actor.h"
#include "Pool.generated.h"

struct FPoolConfigData;
template <typename T>
concept ActorSubclass = std::derived_from<T, AActor>;

UCLASS(Abstract)
class PROJECTDEFENSE_API UPoolSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	
	UFUNCTION(BlueprintCallable, Category = "=== Pool ===")
	AActor* Get(TSubclassOf<AActor> Class, FVector& InitPosition, FRotator& InitRotation);
	
	template<typename T> 
	requires ActorSubclass<T>
	T* Get(const TSubclassOf<T>& Class, FVector& InitPosition, FRotator& InitRotation)
	{
		AActor* FoundActor = Cast<T>(GetOne(Class, InitPosition, InitRotation));
		JASSERT_NULLPTR(IsValid(FoundActor)
			, "Failed to get actor of class %s from pool"
			, *Class->GetName());
		
		return FoundActor;
	}
	UFUNCTION(BlueprintCallable, Category = "=== Pool ===")
	void Return(AActor* Actor);
	
	AActor* CreateNewOne(const FPoolConfigData* Info);
	
	void HideActor(AActor* Actor);
	void ShowActor(AActor* Actor);
	
	virtual void PostGet(AActor* PopedActor);
	virtual void PostReturn(AActor* ReturnedActor);
	virtual TObjectPtr<UDataTable> LoadPoolConfigTable();
	virtual bool IsTargetLevel(UWorld& InWorld) const;
	
protected:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "=== Pool ===")
	TObjectPtr<UDataTable> LoadedPoolConfigTable;
	
	//TODO: 뭔가 GeneratedMap과 GeneratedCountMap이 따로 있는 것이 맘에 안듬
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "=== Pool ===")
	TSet<AActor*> GeneratedMap;
	TMap<UClass*, int32> GeneratedCountMap;
	
	TMap<UClass*, TArray<AActor*>> Pools;	
};
