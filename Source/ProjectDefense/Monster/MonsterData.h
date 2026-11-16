// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "MonsterData.generated.h"

USTRUCT(BlueprintType)
struct FMonsterData : public FTableRowBase
{
	GENERATED_BODY()
	
public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Monster|Data")
	FName MonsterName;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Monster|Data")
	float Hp;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Monster|Data")
	float Attack;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Monster|Data")
	float Defense;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Monster|Data")
	float AttackRange;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Monster|Data")
	int MinCoin;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Monster|Data")
	int MaxCoin;
};
