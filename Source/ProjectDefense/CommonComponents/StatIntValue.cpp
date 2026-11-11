// Fill out your copyright notice in the Description page of Project Settings.


#include "StatIntValue.h"

#include "StatKey.h"

FStatIntValue::FStatIntValue()
	: StatKey(EStatKey::None)
	, Value(0)
	, MinValue(0)
	, MaxValue(100)
{
}

FStatIntValue::FStatIntValue(EStatKey NewStatKey, int32 NewValue, int32 NewMinValue, int32 NewMaxValue)
	: StatKey(NewStatKey)
	, Value(NewValue)
	, MinValue(NewMinValue)
	, MaxValue(NewMaxValue)
{
}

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

int32 FStatIntValue::GetMinValue() const
{
	return MinValue;
}

void FStatIntValue::SetMinValue(int32 NewMinValue)
{
	MinValue = NewMinValue;
	Clamp();
}

int32 FStatIntValue::GetMaxValue() const
{
	return MaxValue;
}

void FStatIntValue::SetMaxValue(int32 NewMaxValue)
{
	MaxValue = NewMaxValue;
	Clamp();
}
