// Fill out your copyright notice in the Description page of Project Settings.


#include "Actor/Bunker/Bunker.h"

#include "Components/SceneComponent.h"
#include "Components/BoxComponent.h"
#include "Net/UnrealNetwork.h"

#include "Core/GameModeBase/PDGameModeBase.h"

ABunker::ABunker()
{
	PrimaryActorTick.bCanEverTick = false;

	bReplicates = true;

	Scene = CreateDefaultSubobject<USceneComponent>(TEXT("Scene"));
	SetRootComponent(Scene);

	Box = CreateDefaultSubobject<UBoxComponent>(TEXT("Box"));
	Box->SetupAttachment(Scene);

	SetNetUpdateFrequency(10);
}

float ABunker::GetBunkerHealth() const
{

	return BunkerHp;
}

float ABunker::GetBunkerMaxHealth() const
{
	return BunkerMaxHp;
}

float ABunker::GetBunkerDefense() const
{
	return BunkerDefense;
}

void ABunker::SetBunkerMaxHealth(float InBunkerMaxHealth)
{
	if (InBunkerMaxHealth < 0) return;

	BunkerMaxHp = InBunkerMaxHealth;
	BunkerHp = FMath::Clamp(BunkerHp, 1.f, BunkerMaxHp);
}

void ABunker::SetBunkerDefense(float InBunkerDefense)
{
	BunkerDefense = InBunkerDefense;
}

EBunkerState ABunker::GetBunkerState() const
{
	return BunkerState;
}

void ABunker::BeginPlay()
{
	Super::BeginPlay();
	
	Box->OnComponentBeginOverlap.AddDynamic(this, &ABunker::OnOverlapBegin);

	//ToDo : 게임 모드에 자신을 추가 해라는 요청 보내기
}

void ABunker::OnOverlapBegin(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (HasAuthority() == false) return;

	if (OtherActor->ActorHasTag("Monster") == false) return;

	OnDamaged.Broadcast();

	if (HasAuthority() == false) return;
	
	APDGameModeBase* PDGMB = GetWorld()->GetAuthGameMode<APDGameModeBase>();
	if (IsValid(PDGMB) == false) return;

	PDGMB->NotifyBunkerReached();
}

void ABunker::GetLifetimeReplicatedProps(TArray< FLifetimeProperty >& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ABunker, BunkerHp);
	DOREPLIFETIME(ABunker, BunkerMaxHp);
	DOREPLIFETIME(ABunker, BunkerDefense);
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

	float CalculatedDamage = DamageAmount;

	if (DamageAmount > 0) {
		CalculatedDamage = FMath::Max(1.f, CalculatedDamage - BunkerDefense);
	}

	BunkerHp = FMath::Clamp((BunkerHp - CalculatedDamage), 0, BunkerMaxHp);

	if (FMath::IsNearlyZero(BunkerHp)) {
		BunkerState = EBunkerState::Destroyed;
	}

	return DamageAmount;
}

