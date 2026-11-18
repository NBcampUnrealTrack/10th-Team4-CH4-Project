#include "StatComponent.h"

#include "JUtility.h"
#include "StatFloatValue.h"
#include "StatIntValue.h"
#include "StatKey.h"
#include "Net/UnrealNetwork.h"


// Sets default values for this component's properties
UStatComponent::UStatComponent()
{
	// Set this component to be initialized when the game starts, and to be ticked every frame.  You can turn these features
	// off to improve performance if you don't need them.
	PrimaryComponentTick.bCanEverTick = false;

	SetIsReplicatedByDefault(true);
}

void UStatComponent::GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(UStatComponent, StatFloatValues);
	DOREPLIFETIME(UStatComponent, StatIntValues);
}

void UStatComponent::CreateNewIntStat(EStatKey StatKey, int32 NewValue, int32 MinValue, int32 MaxValue)
{
	StatIntValues.Add(FStatIntValue(StatKey, NewValue, MinValue, MaxValue));
}

void UStatComponent::CreateNewFloatStat(EStatKey StatKey, float NewValue, float MinValue, float MaxValue)
{
	StatFloatValues.Add(FStatFloatValue(StatKey, NewValue, MinValue, MaxValue));

	PreviousStatFloatValues.Add(StatKey, StatFloatValues.Last().GetValue());
}

/*
 * Stats를 계속 검색해야하는데 이건 좀 별로임...
 * Map으로 구성하면 검색속도가 빨라지긴 하는데, Map은 Replication이 안됨
 * 그러면 TArray와 TMap을 지속적으로 동기화 해야하는데 이건 또 별로임
 * 좋은 생각이 나면 고치자.
 */
void UStatComponent::SetIntStatValue(EStatKey StatKey, int32 NewValue)
{
	FStatIntValue* OutValue = nullptr;
	if (!TryGetValue(StatKey, &OutValue))
	{
		JError("StatKey %s does not exist in StatIntValues"
			, *GET_ENUM_NAME_STRING(EStatKey, StatKey));
		return;
	}

	OutValue->SetValue(NewValue);
}

void UStatComponent::SetFloatStatValue(EStatKey StatKey, float NewValue)
{
	FStatFloatValue* OutValue = nullptr;
	if (!TryGetValue(StatKey, &OutValue))
	{
		JError("StatKey %s does not exist in StatFloatValues"
			, *GET_ENUM_NAME_STRING(EStatKey, StatKey));
		return;
	}

	const float OldValue = OutValue->GetValue();

	OutValue->SetValue(NewValue);

	if (!FMath::IsNearlyEqual(OldValue, OutValue->GetValue()))
	{
		OnFloatStatChanged.Broadcast(StatKey, OutValue->GetValue());
	}
}

int32 UStatComponent::AddIntStatValue(EStatKey StatKey, int32 NewValue)
{
	FStatIntValue* OutValue;
	if (!TryGetValue(StatKey, &OutValue))
	{
		JError("StatKey %s does not exist in StatIntValues"
			, *GET_ENUM_NAME_STRING(EStatKey, StatKey));
		return INT32_MIN;
	}

	OutValue->AddValue(NewValue);
	return OutValue->GetValue();
}

float UStatComponent::AddFloatStatValue(EStatKey StatKey, float NewValue)
{
	FStatFloatValue* OutValue = nullptr;
	if (!TryGetValue(StatKey, &OutValue))
	{
		JError("StatKey %s does not exist in StatFloatValues"
			, *GET_ENUM_NAME_STRING(EStatKey, StatKey));
		return -UE_MAX_FLT;
	}

	const float OldValue = OutValue->GetValue();

	OutValue->AddValue(NewValue);

	const float CurrentValue = OutValue->GetValue();

	if (!FMath::IsNearlyEqual(OldValue, CurrentValue))
	{
		OnFloatStatChanged.Broadcast(StatKey, CurrentValue);
	}

	return CurrentValue;
}

int32 UStatComponent::GetIntStatValue(EStatKey StatKey)
{
	FStatIntValue* OutValue = nullptr;
	if (!TryGetValue(StatKey, &OutValue))
	{
		JError("StatKey %s does not exist in StatIntValues"
			, *GET_ENUM_NAME_STRING(EStatKey, StatKey));
		return 0;
	}

	return OutValue->GetValue();
}

float UStatComponent::GetFloatStatValue(EStatKey StatKey)
{
	FStatFloatValue* OutValue = nullptr;
	if (!TryGetValue(StatKey, &OutValue))
	{
		JError("StatKey %s does not exist in StatFloatValues"
			, *GET_ENUM_NAME_STRING(EStatKey, StatKey));
		return 0.0f;
	}

	return OutValue->GetValue();
}

int32 UStatComponent::GetIntMinStatValue(EStatKey StatKey)
{
	FStatIntValue* OutValue = nullptr;
	if (!TryGetValue(StatKey, &OutValue))
	{
		JError("StatKey %s does not exist in StatIntValues"
			, *GET_ENUM_NAME_STRING(EStatKey, StatKey));
		return 0;
	}

	return OutValue->GetMinValue();
}

float UStatComponent::GetFloatMinStatValue(EStatKey StatKey)
{
	FStatFloatValue* OutValue = nullptr;
	if (!TryGetValue(StatKey, &OutValue))
	{
		JError("StatKey %s does not exist in StatFloatValues"
			, *GET_ENUM_NAME_STRING(EStatKey, StatKey));
		return 0.0f;
	}

	return OutValue->GetMinValue();
}

int32 UStatComponent::GetIntMaxStatValue(EStatKey StatKey)
{
	FStatIntValue* OutValue = nullptr;
	if (!TryGetValue(StatKey, &OutValue))
	{
		JError("StatKey %s does not exist in StatIntValues"
			, *GET_ENUM_NAME_STRING(EStatKey, StatKey));
		return 0;
	}

	return OutValue->GetMaxValue();
}

float UStatComponent::GetFloatMaxStatValue(EStatKey StatKey)
{
	FStatFloatValue* OutValue = nullptr;
	if (!TryGetValue(StatKey, &OutValue))
	{
		JError("StatKey %s does not exist in StatFloatValues"
			, *GET_ENUM_NAME_STRING(EStatKey, StatKey));
		return 0.0f;
	}

	return OutValue->GetMaxValue();
}

void UStatComponent::SetIntMinStatValue(EStatKey StatKey, int32 NewMinValue)
{
	FStatIntValue* OutValue = nullptr;
	if (!TryGetValue(StatKey, &OutValue))
	{
		JError("StatKey %s does not exist in StatIntValues"
			, *GET_ENUM_NAME_STRING(EStatKey, StatKey));
		return;
	}

	OutValue->SetMinValue(NewMinValue);
}

void UStatComponent::SetFloatMinStatValue(EStatKey StatKey, float NewMinValue)
{
	FStatFloatValue* OutValue = nullptr;
	if (!TryGetValue(StatKey, &OutValue))
	{
		JError("StatKey %s does not exist in StatFloatValues"
			, *GET_ENUM_NAME_STRING(EStatKey, StatKey));
		return;
	}

	OutValue->SetMinValue(NewMinValue);
}

void UStatComponent::SetIntMaxStatValue(EStatKey StatKey, int32 NewMaxValue)
{
	FStatIntValue* OutValue = nullptr;
	if (!TryGetValue(StatKey, &OutValue))
	{
		JError("StatKey %s does not exist in StatIntValues"
			, *GET_ENUM_NAME_STRING(EStatKey, StatKey));
		return;
	}

	OutValue->SetMaxValue(NewMaxValue);
}

void UStatComponent::SetFloatMaxStatValue(EStatKey StatKey, float NewMaxValue)
{
	FStatFloatValue* OutValue = nullptr;
	if (!TryGetValue(StatKey, &OutValue))
	{
		JError("StatKey %s does not exist in StatFloatValues"
			, *GET_ENUM_NAME_STRING(EStatKey, StatKey));
		return;
	}

	const float OldValue = OutValue->GetValue();
	const float OldMaxValue = OutValue->GetMaxValue();

	OutValue->SetMaxValue(NewMaxValue);

	const float CurrentValue = OutValue->GetValue();

	if (!FMath::IsNearlyEqual(OldMaxValue, OutValue->GetMaxValue()) || !FMath::IsNearlyEqual(OldValue, CurrentValue))
	{
		OnFloatStatChanged.Broadcast(StatKey, CurrentValue);
	}
}

bool UStatComponent::HasStat(EStatKey StatKey) const
{
	for (const FStatIntValue& StatIntValue : StatIntValues)
	{
		if (StatIntValue.GetStatKey() == StatKey)
		{
			return true;
		}
	}
	for (const FStatFloatValue& StatFloatValue : StatFloatValues)
	{
		if (StatFloatValue.GetStatKey() == StatKey)
		{
			return true;
		}
	}
	return false;
}

bool UStatComponent::TryGetValue(EStatKey StatKey, FStatIntValue** OutValue)
{
	for (FStatIntValue& StatIntValue : StatIntValues)
	{
		if (StatIntValue.GetStatKey() == StatKey)
		{
			*OutValue = &StatIntValue;
			return true;
		}
	}

	*OutValue = nullptr;
	return false;
}

bool UStatComponent::TryGetValue(EStatKey StatKey, FStatFloatValue** OutValue)
{
	for (FStatFloatValue& StatFloatValue : StatFloatValues)
	{
		if (StatFloatValue.GetStatKey() == StatKey)
		{
			*OutValue = &StatFloatValue;
			return true;
		}
	}

	*OutValue = nullptr;
	return false;
}

void UStatComponent::ClearAllStats()
{
	StatIntValues.Empty();
	StatFloatValues.Empty();
}

void UStatComponent::OnRep_StatFloatValues()
{
	TMap<EStatKey, float> CurrentStatFloatValues;

	for (const FStatFloatValue& Stat : StatFloatValues)
	{
		const EStatKey StatKey = Stat.GetStatKey();
		const float CurrentValue = Stat.GetValue();

		CurrentStatFloatValues.Add(StatKey, CurrentValue);

		const float* PreviousValue = PreviousStatFloatValues.Find(StatKey);

		// 이전에 복제받은 값이 있고, 실제 값이 변경된 경우에만 이벤트 발생
		if (PreviousValue && !FMath::IsNearlyEqual(*PreviousValue, CurrentValue))
		{
			OnFloatStatChanged.Broadcast(StatKey, CurrentValue);
		}
	}

	// 현재 값을 다음 비교를 위한 이전 값으로 저장
	PreviousStatFloatValues = MoveTemp(CurrentStatFloatValues);
}
