// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "StatComponent.generated.h"

enum class EStatKey : uint8;
struct FStatIntValue;
struct FStatFloatValue;

DECLARE_MULTICAST_DELEGATE_TwoParams(FOnFloatStatChanged, EStatKey, float);

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class PROJECTDEFENSE_API UStatComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	// Sets default values for this component's properties
	UStatComponent();

	virtual void GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const override;
	void CreateNewIntStat(EStatKey StatKey, int32 NewValue, int32 MinValue, int32 MaxValue);
	void CreateNewFloatStat(EStatKey StatKey, float NewValue, float MinValue, float MaxValue);
	
	void SetIntStatValue(EStatKey StatKey, int32 NewValue);
	void SetFloatStatValue(EStatKey StatKey, float NewValue);
	
	int32 AddIntStatValue(EStatKey StatKey, int32 NewValue);
	float AddFloatStatValue(EStatKey StatKey, float NewValue);
	
	int32 GetIntStatValue(EStatKey StatKey);
	float GetFloatStatValue(EStatKey StatKey);
	
	int32 GetIntMinStatValue(EStatKey StatKey);
	float GetFloatMinStatValue(EStatKey StatKey);
	
	int32 GetIntMaxStatValue(EStatKey StatKey);
	float GetFloatMaxStatValue(EStatKey StatKey);
	
	void SetIntMinStatValue(EStatKey StatKey, int32 NewMinValue);
	void SetFloatMinStatValue(EStatKey StatKey, float NewMinValue);
	
	void SetIntMaxStatValue(EStatKey StatKey, int32 NewMaxValue);
	void SetFloatMaxStatValue(EStatKey StatKey, float NewMaxValue);
	
	bool HasStat(EStatKey StatKey) const;
	bool TryGetValue(EStatKey StatKey, FStatIntValue** OutValue);
	bool TryGetValue(EStatKey StatKey, FStatFloatValue** OutValue);
	
	void ClearAllStats();

	UFUNCTION()
	void OnRep_StatFloatValues();

	FOnFloatStatChanged OnFloatStatChanged;
	
protected:
	UPROPERTY(EditAnywhere, Replicated, BlueprintReadWrite, Category = "===StatValue===")
	TArray<FStatIntValue> StatIntValues;
	
	UPROPERTY(EditAnywhere, ReplicatedUsing = OnRep_StatFloatValues, BlueprintReadWrite, Category = "===StatValue===")
	TArray<FStatFloatValue> StatFloatValues;

	TMap<EStatKey, float> PreviousStatFloatValues;
};
