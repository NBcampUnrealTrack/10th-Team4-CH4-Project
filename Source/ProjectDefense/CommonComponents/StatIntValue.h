// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimBlueprintGeneratedClass.h"
#include "StatIntValue.generated.h"

enum class EStatKey : uint8;
/*
 * Clamp함수는 공통인데 클래스로 하면 UObject를 상속해야하고
 * USTRUCT로 하면 상속이 안되서 Detail에서 보여지게 할 수 없고...
 * 좋은 방법이 생각나면 해보자....
 */
USTRUCT(Blueprintable)
struct FStatIntValue 
{
	GENERATED_BODY()
	
public:
	FStatIntValue();
	FStatIntValue(EStatKey NewStatKey, int32 NewValue, int32 NewMinValue, int32 NewMaxValue);
	void Clamp();
	
	int32 GetValue() const;
	void SetValue(int32 NewValue);
	void AddValue(int32 AddValue);
	
	EStatKey GetStatKey() const;
	void SetStatKey(EStatKey NewStatKey);
	
	int32 GetMinValue() const;
	void SetMinValue(int32 NewMinValue);
	
	int32 GetMaxValue() const;
	void SetMaxValue(int32 NewMaxValue);
	
protected:
	UPROPERTY(EditAnywhere, blueprintReadWrite, Category = "===StatValue===");
	EStatKey StatKey;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "===StatValue===")
	int32 Value;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite,Category = "===StatValue===")
	int32 MinValue;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "===StatValue===")
	int32 MaxValue;
};
