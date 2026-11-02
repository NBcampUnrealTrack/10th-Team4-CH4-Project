#include "PDMonsterCharacter.h"

#include "JUtility.h"
#include "Net/UnrealNetwork.h"

// Sets default values
APDMonsterCharacter::APDMonsterCharacter()
{
	// Set this character to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;
	
	DestroyDelay = 5.0f;
}

void APDMonsterCharacter::GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	
	DOREPLIFETIME(APDMonsterCharacter, MonsterState);
}

// Called every frame
void APDMonsterCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
}

// Called to bind functionality to input
void APDMonsterCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
}

void APDMonsterCharacter::SetMonsterState(EMonsterState NewState)
{
	MonsterState = NewState;
}

EMonsterState APDMonsterCharacter::GetMonsterState() const
{
	return MonsterState;
}

void APDMonsterCharacter::DestroyWithDestory()
{
	if (IsPendingDestroy)
	{
		return;
	}
	
	if (!Destroy())
	{
		JError("Failed to destroy monster character: %s", *GetName());
		return;
	}
	
	IsPendingDestroy = true;
}

float APDMonsterCharacter::TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent,
                                      class AController* EventInstigator, AActor* DamageCauser)
{
	if (!HasAuthority())
	{
		return -1.0f;
	}
	
	Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);
	
	SetMonsterState(EMonsterState::Death);
	
	GetWorld()->GetTimerManager().SetTimer(
		DestroyTimerHandle
		, this
		, &APDMonsterCharacter::DestroyWithDestory
		, DestroyDelay
		, false
	);
	
	return DamageAmount;
}
