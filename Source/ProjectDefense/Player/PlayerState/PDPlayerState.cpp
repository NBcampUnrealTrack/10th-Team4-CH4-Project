#include "PDPlayerState.h"
#include "Net/UnrealNetwork.h"
#include "CommonComponents/StatKey.h"
#include "CommonComponents/StatComponent.h"
#include "Player/Inventory/PDInventoryComponent.h"

APDPlayerState::APDPlayerState()
{
	bReplicates = true;

	InventoryComponent = CreateDefaultSubobject<UPDInventoryComponent>(TEXT("InventoryComponent"));
	StatComponent = CreateDefaultSubobject<UStatComponent>(TEXT("StatComponent"));

	// 초기 체력 설정
	StatComponent->CreateNewFloatStat(EStatKey::Hp, 10.0f, 0.f, 100.f);
}

void APDPlayerState::BeginPlay()
{
	Super::BeginPlay();

	if (!IsValid(StatComponent))
	{
		return;
	}

	StatComponent->OnFloatStatChanged.AddUObject(this, &APDPlayerState::HandleFloatStatChanged);

	if (!HasAuthority())
	{
		return;
	}

	InitializeDefaultInventory();
}

void APDPlayerState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	// 골드: 소유자에게만 복제
	DOREPLIFETIME_CONDITION(APDPlayerState, Gold, COND_OwnerOnly);

	// 무기 정보
	DOREPLIFETIME(APDPlayerState, PrimaryWeapon);
	DOREPLIFETIME(APDPlayerState, SecondaryWeapon);
	DOREPLIFETIME(APDPlayerState, PrimaryWeaponId);
	DOREPLIFETIME(APDPlayerState, SecondaryWeaponId);
	DOREPLIFETIME(APDPlayerState, EquippedWeaponSlot);

	// 사망 상태
	DOREPLIFETIME(APDPlayerState, bIsDead);
}

// 이름
void APDPlayerState::SetPlayerName(const FString& NewPlayerName)
{
	if (!HasAuthority())
	{
		return;
	}

	if (GetPlayerName() == NewPlayerName)
	{
		return;
	}

	Super::SetPlayerName(NewPlayerName);

	OnPlayerNameChanged.Broadcast();
}

void APDPlayerState::OnRep_PlayerName()
{
	Super::OnRep_PlayerName();

	OnPlayerNameChanged.Broadcast();
}

void APDPlayerState::HandleFloatStatChanged(EStatKey StatKey, float NewValue)
{
	if (StatKey != EStatKey::Hp)
	{
		return;
	}

	OnHealthChanged.Broadcast(NewValue, GetMaxHealth());
}

// 체력
void APDPlayerState::SetCurrentHealth(float NewHealth)
{
	// 서버에서만 체력 변경 가능
	if (!HasAuthority() || !IsValid(StatComponent))
	{
		return;
	}
	
	StatComponent->SetFloatStatValue(EStatKey::Hp, NewHealth);
}

float APDPlayerState::GetCurrentHealth() const
{
	if (!IsValid(StatComponent))
	{
		return 0.f;
	}

	if (!StatComponent->HasStat(EStatKey::Hp))
	{
		UE_LOG(LogTemp,Warning, TEXT("[Health] Hp not found. Authority: %d"),HasAuthority());

		return 0.f;
	}

	return StatComponent->GetFloatStatValue(EStatKey::Hp);
}

float APDPlayerState::GetMaxHealth() const
{
	if (!IsValid(StatComponent))
	{
		return 0.f;
	}

	if (!StatComponent->HasStat(EStatKey::Hp))
	{
		UE_LOG(LogTemp, Warning, TEXT("[Health] Max Hp not found. Authority: %d"), HasAuthority());

		return 0.f;
	}

	return StatComponent->GetFloatMaxStatValue(EStatKey::Hp);
}

// 골드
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

	// 골드 변경 알림
	OnGoldChanged.Broadcast(Gold);
}

void APDPlayerState::AddGold(int32 Amount)
{
	// 서버에서만 골드 변경 가능
	if (!HasAuthority() || Amount <= 0)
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

void APDPlayerState::OnRep_Gold()
{
	// 골드 변경 알림 (클라이언트 - ReplicatedUsing)
	OnGoldChanged.Broadcast(Gold);
}

// 인벤토리
UPDInventoryComponent* APDPlayerState::GetInventoryComponent() const
{
	return InventoryComponent;
}

TArray<FName> APDPlayerState::GetOwnedWeaponIds() const
{
	if (!IsValid(InventoryComponent))
	{
		return {};
	}

	return InventoryComponent->GetOwnedWeaponIds();
}

void APDPlayerState::InitializeDefaultInventory()
{
	if (!HasAuthority() || !InventoryComponent)
	{
		return;
	}

	const FName DefaultWeaponId = FName(TEXT("W00")); // Pistol

	// 기본 지급 무기: 권총
	if (InventoryComponent->HasWeapon(DefaultWeaponId))
	{
		return;
	}

	InventoryComponent->AddWeapon(DefaultWeaponId);

	UE_LOG(LogTemp, Warning, TEXT("[Inventory] Default Weapon Initialized: %s"), *DefaultWeaponId.ToString());
}

// 사망 상태 관리
void APDPlayerState::SetIsDead(bool bNewIsDead)
{
	if (!HasAuthority() || bIsDead == bNewIsDead)
	{
		return;
	}

	bIsDead = bNewIsDead;

	// 사망 상태 변경 알림
	OnDeathChanged.Broadcast(bIsDead);
}

void APDPlayerState::OnRep_IsDead()
{
	// 사망 상태 변경 알림
	OnDeathChanged.Broadcast(bIsDead);
}

// 무기
bool APDPlayerState::SetPrimaryWeapon(EWeaponType NewWeaponType, FName NewWeaponId)
{
	if (!HasAuthority())
	{
		return false;
	}

	// 주무기 슬롯에 허용된 종류인지 확인
	const bool bIsValidWeaponType =
		NewWeaponType == EWeaponType::None ||
		NewWeaponType == EWeaponType::AssaultRifle ||
		NewWeaponType == EWeaponType::Shotgun ||
		NewWeaponType == EWeaponType::SniperRifle;
	
	if (!bIsValidWeaponType)
	{
		return false;
	}

	// 무기가 없는 상태라면 ID도 초기화
	if (NewWeaponType == EWeaponType::None)
	{
		NewWeaponId = NAME_None;
	}
	// 무기가 있다면 유효한 ID가 필요
	else
	{
		if (NewWeaponId.IsNone())
		{
			return false;
		}

		// 인벤토리에 해당 무기가 있는지 확인
		if (!InventoryComponent || !InventoryComponent->HasWeapon(NewWeaponId))
		{
			return false;
		}
	}

	// 변경이 없다면 종료
	if (PrimaryWeapon == NewWeaponType && PrimaryWeaponId == NewWeaponId)
	{
		return true;
	}

	PrimaryWeapon = NewWeaponType;
	PrimaryWeaponId = NewWeaponId;

	// 무기 변경 알림
	OnWeaponChanged.Broadcast();

	return true;
}

void APDPlayerState::OnRep_PrimaryWeapon()
{
	// 주무기 변경 알림
	OnWeaponChanged.Broadcast();
}

void APDPlayerState::SetEquippedWeaponSlot(EWeaponSlot NewSlot)
{
	if (!HasAuthority())
	{
		return;
	}

	// 허용된 슬롯인지 확인
	if (NewSlot != EWeaponSlot::Primary && NewSlot != EWeaponSlot::Secondary)
	{
		return;
	}

	// 인벤토리 유효성 확인
	if (!InventoryComponent)
	{
		return;
	}

	// 슬롯별 무기 소유 여부 확인
	if (NewSlot == EWeaponSlot::Primary)
	{
		// 주무기가 없거나 소유하지 않은 경우
		if (PrimaryWeapon == EWeaponType::None || !InventoryComponent->HasWeapon(PrimaryWeaponId))
		{
			return;
		}
	}
	else if (NewSlot == EWeaponSlot::Secondary)
	{
		// 보조무기가 없거나 소유하지 않은 경우
		if (SecondaryWeapon == EWeaponType::None || !InventoryComponent->HasWeapon(SecondaryWeaponId))
		{
			return;
		}
	}

	// 이미 장착된 슬롯이라면 종료
	if (EquippedWeaponSlot == NewSlot)
	{
		return;
	}

	EquippedWeaponSlot = NewSlot;

	// 무기 변경 알림
	OnWeaponChanged.Broadcast();
}

void APDPlayerState::OnRep_EquippedWeaponSlot()
{
	// 무기 변겨 알림
	OnWeaponChanged.Broadcast();
}
