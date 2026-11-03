// Fill out your copyright notice in the Description page of Project Settings.


#include "StatFloatValue.h"

void FStatFloatValue::SetStatKey(EStatKey NewStatKey)
{
	StatKey = NewStatKey;
}

void FStatFloatValue::SetValue(float NewValue)
{
	Value = NewValue;
}

float FStatFloatValue::GetValue() const
{
	return Value;
}

void FStatFloatValue::AddValue(float NewValue)
{
	Value += NewValue;
}

EStatKey FStatFloatValue::GetStatKey() const
{
	return StatKey;
}
