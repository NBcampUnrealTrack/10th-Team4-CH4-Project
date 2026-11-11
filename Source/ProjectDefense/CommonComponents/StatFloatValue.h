// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "StatFloatValue.generated.h"

enum class EStatKey : uint8;
/**
 * 
 */
USTRUCT(Blueprintable)
struct FStatFloatValue 
{
	GENERATED_BODY()
	
public:
	FStatFloatValue();
	FStatFloatValue(EStatKey NewStatKey, float NewValue, float NewMinValue, float NewMaxValue);
	
	void Clamp();
	
	void SetStatKey(EStatKey NewStatKey) ;
	EStatKey GetStatKey() const;
	
	void SetValue(float NewValue);
	void AddValue(float NewValue);
	float GetValue() const;
	
	float GetMinValue() const;
	void SetMinValue(float NewMinValue);
	
	float GetMaxValue() const;
	void SetMaxValue(float NewMaxValue);
protected:
	UPROPERTY(EditAnywhere, blueprintReadWrite, Category = "===StatValue===");
	EStatKey StatKey;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "===StatValue===")
	float Value;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "===StatValue===")
	float MinValue;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "===StatValue===")
	float MaxValue;
};
