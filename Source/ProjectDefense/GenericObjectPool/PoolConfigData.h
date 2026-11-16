// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PoolConfigData.generated.h"

USTRUCT(BlueprintType)
struct FPoolConfigData : public FTableRowBase
{
	GENERATED_BODY()
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TSubclassOf<AActor> ActorClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 InitialSize = 10;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 MaxSize = 10000;
};
