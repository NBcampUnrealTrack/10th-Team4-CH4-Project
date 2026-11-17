// Fill out your copyright notice in the Description page of Project Settings.


#include "Actor/Bunker/Bunker.h"

#include "JUtility.h"
#include "Components/SceneComponent.h"
#include "Components/BoxComponent.h"
#include "Net/UnrealNetwork.h"

#include "Core/GameModeBase/PDGameModeBase.h"
#include "CommonComponents/StatComponent.h"
#include "CommonComponents/StatKey.h"
#include "Subsystems/ImportantObjectsCache.h"
#include "Actor/Bunker/Mortar.h"

ABunker::ABunker()
{
	PrimaryActorTick.bCanEverTick = false;

	bReplicates = true;
	bAlwaysRelevant = true;

	Scene = CreateDefaultSubobject<USceneComponent>(TEXT("Scene"));
	SetRootComponent(Scene);

	Box = CreateDefaultSubobject<UBoxComponent>(TEXT("Box"));
	Box->SetupAttachment(Scene);

	StatComponent = CreateDefaultSubobject<UStatComponent>(TEXT("StatComponent"));
	StatComponent->SetIsReplicated(true);
	StatComponent->CreateNewFloatStat(EStatKey::Hp, BunkerHp, 0, BunkerHp);
	StatComponent->CreateNewFloatStat(EStatKey::Defense, BunkerDefense, 0, BunkerDefense);

	MortarAttachPoint = CreateDefaultSubobject<USceneComponent>(TEXT("MortarAttachPoint"));
	MortarAttachPoint->SetupAttachment(Scene);

	SetNetUpdateFrequency(10);
}

float ABunker::GetBunkerHealth() const
{
	return StatComponent->GetFloatStatValue(EStatKey::Hp);
}

float ABunker::GetBunkerMaxHealth() const
{
	return StatComponent->GetFloatMaxStatValue(EStatKey::Hp);
}

float ABunker::GetBunkerDefense() const
{
	return StatComponent->GetFloatStatValue(EStatKey::Defense);
}

void ABunker::SetBunkerMaxHealth(float InBunkerMaxHealth)
{
	if (InBunkerMaxHealth < 0) return;

	StatComponent->SetFloatMaxStatValue(EStatKey::Hp, InBunkerMaxHealth);
}

void ABunker::SetBunkerDefense(float InBunkerDefense)
{
	StatComponent->SetFloatStatValue(EStatKey::Defense, InBunkerDefense);
}

EBunkerState ABunker::GetBunkerState() const
{
	return BunkerState;
}

void ABunker::ApplyBunkerStat(EBunkerStatType BunkerStatType, float Amount)
{
	if (!IsValid(StatComponent))
	{
		return;
	}

	if (BunkerStatType == EBunkerStatType::None) return;

	if (BunkerStatType == EBunkerStatType::Hp) {
		StatComponent->SetFloatMaxStatValue(
			EStatKey::Hp,
			StatComponent->GetFloatMaxStatValue(EStatKey::Hp) + Amount
		);

		StatComponent->AddFloatStatValue(
			EStatKey::Hp,
			Amount
		);

		OnFixed.Broadcast();

		return;
	}

	if (BunkerStatType == EBunkerStatType::Defense) {
		StatComponent->SetFloatMaxStatValue(
			EStatKey::Defense,
			StatComponent->GetFloatMaxStatValue(EStatKey::Defense) + Amount
		);

		StatComponent->AddFloatStatValue(
			EStatKey::Defense,
			Amount
		);

		return;
	}

	if (BunkerStatType == EBunkerStatType::Repair) {
		StatComponent->AddFloatStatValue(
			EStatKey::Hp,
			Amount
		);

		OnFixed.Broadcast();
		return;
	}

	if (BunkerStatType == EBunkerStatType::Mortar) {
		InstallMortar();

		return;
	}

	if (BunkerStatType == EBunkerStatType::MortarAmmo) {
		if (!IsValid(InstalledMortar))
		{
			return;
		}

		InstalledMortar->AddAmmo(Amount);

		return;
	}
}

void ABunker::BeginPlay()
{
	Super::BeginPlay();

	UImportantObjectsCache* ImportantObjectsCache = GetWorld()->GetSubsystem<UImportantObjectsCache>();
	JASSERT(ImportantObjectsCache, "ImportantObjectsCache is null in ABunker::BeginPlay");

	ImportantObjectsCache->SetBunker(this);

	Box->OnComponentBeginOverlap.AddDynamic(this, &ABunker::OnOverlapBegin);

	if (IsValid(StatComponent))
	{
		StatComponent->OnFloatStatChanged.AddUObject(this,&ABunker::HandleStatChanged);
	}

	//ToDo : 게임 모드에 자신을 추가 해라는 요청 보내기
}

void ABunker::OnOverlapBegin(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (HasAuthority() == false) return;

	if (OtherActor->ActorHasTag("Monster") == false) return;

	OnDamaged.Broadcast();

	if (HasAuthority() == false) return;

	/*APDGameModeBase* PDGMB = GetWorld()->GetAuthGameMode<APDGameModeBase>();
	if (IsValid(PDGMB) == false) return;

	PDGMB->NotifyBunkerReached();*/
}

void ABunker::InstallMortar()
{
	if (!HasAuthority() || !IsAlive() || IsValid(InstalledMortar.Get()) || !MortarClass)
	{
		return;
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = this;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	AMortar* NewMortar = GetWorld()->SpawnActor<AMortar>(MortarClass, MortarAttachPoint->GetComponentTransform(), SpawnParams);

	if (!IsValid(NewMortar))
	{
		return;
	}

	NewMortar->AttachToComponent(MortarAttachPoint, FAttachmentTransformRules::KeepWorldTransform);
	InstalledMortar = NewMortar;
	OnInstalledMortarChanged.Broadcast();
}

void ABunker::OnRep_InstalledMortar()
{
	OnInstalledMortarChanged.Broadcast();
}

bool ABunker::IsAlive()
{
	return BunkerState == EBunkerState::Preserved;
}

void ABunker::GetLifetimeReplicatedProps(TArray< FLifetimeProperty >& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ABunker, StatComponent);
	DOREPLIFETIME(ABunker, BunkerState);
	DOREPLIFETIME(ABunker, InstalledMortar);
}

float ABunker::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	if (!HasAuthority())
	{
		return 0.f;
	}

	if (FMath::IsNearlyZero(DamageAmount) || DamageAmount < 0) {
		return 0.f;
	}

	Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);

	if (BunkerState == EBunkerState::Destroyed) return 0.f;

	float CalculatedDamage = DamageAmount;

	if (DamageAmount > 0) {
		CalculatedDamage = FMath::Max(1.f, CalculatedDamage - StatComponent->GetFloatStatValue(EStatKey::Defense));
	}

	const float RemainingHp = StatComponent->AddFloatStatValue(EStatKey::Hp, -CalculatedDamage);

	if (FMath::IsNearlyZero(RemainingHp) || RemainingHp <= 0.0f) {
		BunkerState = EBunkerState::Destroyed;

		APDGameModeBase* PDGMB = GetWorld()->GetAuthGameMode<APDGameModeBase>();
		if (IsValid(PDGMB))
		{
			PDGMB->NotifyBunkerDestroyed();
		}
	}

	return DamageAmount;
}

void ABunker::HandleStatChanged(EStatKey StatKey, float NewValue)
{
	if (StatKey != EStatKey::Hp)
	{
		return;
	}

	OnHealthChanged.Broadcast();
}

void ABunker::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);

	UImportantObjectsCache* ImportantObjectsCache = GetWorld()->GetSubsystem<UImportantObjectsCache>();
	JASSERT(ImportantObjectsCache, "ImportantObjectsCache is null in ABunker::EndPlay");

	ImportantObjectsCache->SetBunker(nullptr);
}
