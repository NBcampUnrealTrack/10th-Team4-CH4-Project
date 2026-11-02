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
	DOREPLIFETIME_CONDITION(APDPlayerState, Gold, COND_OwnerOnly);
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

void APDPlayerState::SetGold(int32 NewGold)
{
	// 서버에서만 골드 변경 가능
	if (!HasAuthority())
	{
		return;
	}

	// 골드 범위 제한
	NewGold = FMath::Max(0, NewGold);

	// 골드 변경 없을 경우 종료
	if (Gold == NewGold)
	{
		return;
	}

	Gold = NewGold;

	// 골드 변경 알림 (서버 - 명시적 호출)
	OnGoldChanged.Broadcast(Gold);
}

void APDPlayerState::AddGold(int32 Amount)
{
	// 서버에서만 골드 변경 가능
	if (!HasAuthority())
	{
		return;
	}

	SetGold(Gold + Amount);
}

void APDPlayerState::OnRep_CurrentHealth()
{
	// 체력 변경 알림 (클라이언트 - ReplicatedUsing)
	OnHealthChanged.Broadcast(CurrentHealth, MaxHealth);
}

void APDPlayerState::OnRep_Gold()
{
	// 골드 변경 알림 (클라이언트 - ReplicatedUsing)
	OnGoldChanged.Broadcast(Gold);
}
