// Fill out your copyright notice in the Description page of Project Settings.


#include "StatFloatValue.h"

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

void FStatFloatValue::AddValue(float NewValue)
{
	Value += NewValue;
	Clamp();
}

EStatKey FStatFloatValue::GetStatKey() const
{
	return StatKey;
}
