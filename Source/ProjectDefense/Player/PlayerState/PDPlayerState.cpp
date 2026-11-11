#include "PDPlayerState.h"
#include "Net/UnrealNetwork.h"
#include "Player/Inventory/PDInventoryComponent.h"

APDPlayerState::APDPlayerState()
{
	bReplicates = true;

	InventoryComponent = CreateDefaultSubobject<UPDInventoryComponent>(TEXT("InventoryComponent"));
}

void APDPlayerState::BeginPlay()
{
	Super::BeginPlay();

	// 서버에서만 작동
	if (!HasAuthority())
	{
		return;
	}

	// 초기 체력 설정
	SetCurrentHealth(MaxHealth);

	// 기본 무기 지급
	InitializeDefaultInventory();
}

void APDPlayerState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(APDPlayerState, CurrentHealth);
	DOREPLIFETIME_CONDITION(APDPlayerState, Gold, COND_OwnerOnly);
	DOREPLIFETIME(APDPlayerState, PrimaryWeapon);
	DOREPLIFETIME(APDPlayerState, SecondaryWeapon);
	DOREPLIFETIME(APDPlayerState, PrimaryWeaponId);
	DOREPLIFETIME(APDPlayerState, SecondaryWeaponId);
	DOREPLIFETIME(APDPlayerState, EquippedWeaponSlot);
	DOREPLIFETIME(APDPlayerState, bIsDead);
}

void APDPlayerState::SetPlayerName(const FString& NewPlayerName)
{
	if (!HasAuthority())
	{
		return;
	}

	Super::SetPlayerName(NewPlayerName);

	OnPlayerNameChanged.Broadcast();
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

bool APDPlayerState::TrySpendGold(int32 Amount)
{
	// 서버에서만 작동
	if (!HasAuthority())
	{
		return false;
	}

	if (Amount <= 0)
	{
		return false;
	}

	if (Gold < Amount)
	{
		return false;
	}

	SetGold(Gold - Amount);

	return true;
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

void APDPlayerState::OnRep_PlayerName()
{
	Super::OnRep_PlayerName();

	OnPlayerNameChanged.Broadcast();
}

TArray<FName> APDPlayerState::GetOwnedWeaponIds() const
{
	if (!IsValid(InventoryComponent)) {
		return TArray<FName>();
	}

	return InventoryComponent->GetOwnedWeaponIds();
}

void APDPlayerState::OnRep_IsDead()
{
	OnDeathChanged.Broadcast(bIsDead);
}

void APDPlayerState::SetIsDead(bool bNewIsDead)
{
	if (!HasAuthority() || bIsDead == bNewIsDead)
	{
		return;
	}

	bIsDead = bNewIsDead;

	OnDeathChanged.Broadcast(bIsDead);
}

void APDPlayerState::SetPrimaryWeapon(EWeaponType NewWeaponType, FName NewWeaponId)
{
	if (!HasAuthority())
	{
		return;
	}

	// 주무기 슬롯에 허용된 종류인지 확인
	if (NewWeaponType != EWeaponType::None &&
		NewWeaponType != EWeaponType::AssaultRifle &&
		NewWeaponType != EWeaponType::Shotgun &&
		NewWeaponType != EWeaponType::SniperRifle)
	{
		return;
	}

	if (NewWeaponType != EWeaponType::None && NewWeaponId.IsNone())
	{
		return;
	}

	PrimaryWeapon = NewWeaponType;
	PrimaryWeaponId = NewWeaponId;

	OnWeaponChanged.Broadcast();
}

void APDPlayerState::SetEquippedWeaponSlot(EWeaponSlot NewSlot)
{
	if (!HasAuthority())
	{
		return;
	}

	// 주무기가 없을 경우 장착할 수 없음
	if (NewSlot == EWeaponSlot::Primary && PrimaryWeapon == EWeaponType::None)
	{
		return;
	}

	EquippedWeaponSlot = NewSlot;
}

void APDPlayerState::InitializeDefaultInventory()
{
	if (!HasAuthority() || !InventoryComponent)
	{
		return;
	}

	// 기본 지급 무기: 권총
	InventoryComponent->AddWeapon(FName("Pistol"));

	UE_LOG(LogTemp, Warning, TEXT("[Inventory] Initialize: %s / HasPistol: %d"), *GetName(), InventoryComponent->HasWeapon(FName("Pistol")));
}
