// Fill out your copyright notice in the Description page of Project Settings.


#include "StatFloatValue.h"

#include "StatKey.h"

FStatFloatValue::FStatFloatValue()
	: StatKey(EStatKey::None)
	, Value(0.f)
	, MinValue(0.f)
	, MaxValue(1000.f)
{
}

FStatFloatValue::FStatFloatValue(EStatKey NewStatKey, float NewValue, float NewMinValue, float NewMaxValue)
	: StatKey(NewStatKey)
	, Value(NewValue)
	, MinValue(NewMinValue)
	, MaxValue(NewMaxValue)
{
}

void FStatFloatValue::Clamp()
{
	Value = FMath::Clamp(Value, MinValue, MaxValue);
}

void FStatFloatValue::SetStatKey(EStatKey NewStatKey)
{
	StatKey = NewStatKey;
}

void FStatFloatValue::SetValue(float NewValue)
{
	Value = NewValue;
	Clamp();
}

float FStatFloatValue::GetValue() const
{
	return Value;
}

float FStatFloatValue::GetMinValue() const
{
	return MinValue;
}

void FStatFloatValue::SetMinValue(float NewMinValue)
{
	MinValue = NewMinValue;
	Clamp();
}

float FStatFloatValue::GetMaxValue() const
{
	return MaxValue;
}

void FStatFloatValue::SetMaxValue(float NewMaxValue)
{
	MaxValue = NewMaxValue;
	Clamp();
}

void FStatFloatValue::AddValue(float NewValue)
{
	Value += NewValue;
	Clamp();
}

EStatKey FStatFloatValue::GetStatKey() const
{
	return StatKey;
}
