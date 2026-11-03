// Fill out your copyright notice in the Description page of Project Settings.


#include "StatIntValue.h"

void FStatIntValue::Clamp()
{
	Value = FMath::Clamp(Value, MinValue, MaxValue);
}

int32 FStatIntValue::GetValue() const
{
	return Value;
}

void FStatIntValue::SetValue(int32 NewValue)
{
	Value = NewValue;
	Clamp();
}

void FStatIntValue::AddValue(int32 AddValue)
{
	Value += AddValue;
	Clamp();
}

EStatKey FStatIntValue::GetStatKey() const
{
	return StatKey;
}

void FStatIntValue::SetStatKey(EStatKey NewStatKey)
{
	StatKey = NewStatKey;
}
