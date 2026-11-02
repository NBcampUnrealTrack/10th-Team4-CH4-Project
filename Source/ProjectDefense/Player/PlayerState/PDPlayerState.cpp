#include "PDPlayerState.h"
#include "Net/UnrealNetwork.h"

APDPlayerState::APDPlayerState()
{
	bReplicates = true;
}

void APDPlayerState::BeginPlay()
{
	Super::BeginPlay();

	// 초기 체력 설정
	if (HasAuthority())
	{
		SetCurrentHealth(MaxHealth);
	}
}

void APDPlayerState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(APDPlayerState, CurrentHealth);
}

void APDPlayerState::SetCurrentHealth(float NewHealth)
{
	// 서버에서만 체력 변경 가능
	if (!HasAuthority())
	{
		return;
	}

	// 체력 범위 제한
	NewHealth = FMath::Clamp(NewHealth, 0.f, MaxHealth);

	// 체력 변경 없을 경우 종료
	if (FMath::IsNearlyEqual(CurrentHealth, NewHealth))
	{
		return;
	}

	CurrentHealth = NewHealth;

	// 체력 변경 알림 (서버 - 명시적 호출)
	OnHealthChanged.Broadcast(CurrentHealth, MaxHealth);
}

void APDPlayerState::OnRep_CurrentHealth()
{
	// 체력 변경 알림 (클라이언트 - ReplicatedUsing)
	OnHealthChanged.Broadcast(CurrentHealth, MaxHealth);
}
