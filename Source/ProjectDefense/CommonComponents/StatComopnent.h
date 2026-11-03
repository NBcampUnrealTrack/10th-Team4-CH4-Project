// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "StatComopnent.generated.h"


struct FStatIntValue;
struct FStatFloatValue;

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class PROJECTDEFENSE_API UStatComopnent : public UActorComponent
{
	GENERATED_BODY()

public:
	// Sets default values for this component's properties
	UStatComopnent();

	virtual void GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const override;
	void SetIntStatValue(EStatKey StatKey, int32 NewValue);
	void SetFloatStatValue(EStatKey StatKey, float NewValue);
	
	void AddIntStatValue(EStatKey StatKey, int32 NewValue);
	void AddFloatStatValue(EStatKey StatKey, float NewValue);
	
	int GetIntStatValue(EStatKey StatKey);
	float GetFloatStatValue(EStatKey StatKey);
	
	bool HasStat(EStatKey StatKey) const;
	bool TryGetValue(EStatKey StatKey, FStatIntValue* OutValue);
	bool TryGetValue(EStatKey StatKey, FStatFloatValue* OutValue);
protected:
	UPROPERTY(EditAnywhere, Replicated, BlueprintReadWrite, Category = "===StatValue===")
	TArray<FStatIntValue> StatIntValues;
	
	UPROPERTY(EditAnywhere, Replicated, BlueprintReadWrite, Category = "===StatValue===")
	TArray<FStatFloatValue> StatFloatValues;
};
