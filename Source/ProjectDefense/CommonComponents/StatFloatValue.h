// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "StatTypes.h"

#include "StatFloatValue.generated.h"

/**
 * 
 */
USTRUCT()
struct FStatFloatValue 
{
	GENERATED_BODY()
	
public:
	void Clamp();
	
	void SetStatKey(EStatKey NewStatKey) ;
	EStatKey GetStatKey() const;
	
	void SetValue(float NewValue);
	void AddValue(float NewValue);
	float GetValue() const;

private:
	UPROPERTY(EditAnywhere, blueprintReadWrite, Category = "===StatValue===");
	EStatKey StatKey;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "===StatValue===")
	float Value;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "===StatValue===")
	float MaxValue;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "===StatValue===")
	float MinValue;
};
