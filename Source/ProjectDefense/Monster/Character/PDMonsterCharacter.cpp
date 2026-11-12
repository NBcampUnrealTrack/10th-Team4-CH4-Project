#include "PDMonsterCharacter.h"

#include "IngameTags.h"
#include "IngameUtility.h"
#include "JUtility.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "Net/UnrealNetwork.h"
#include "CommonComponents/StatComponent.h"
#include "CommonComponents/StatKey.h"
#include "Components/CapsuleComponent.h"
#include "Core/GameModeBase/PDGameModeBase.h"
#include "DynamicMesh/DynamicMesh3.h"
#include "Engine/DamageEvents.h"
#include "Engine/OverlapResult.h"
#include "Kismet/GameplayStatics.h"
#include "Monster/MonsterData.h"
#include "Monster/AiController/PDAiController.h"
#include "Perception/AISenseConfig_Damage.h"
#include "Perception/AISense_Damage.h"

// Sets default values
APDMonsterCharacter::APDMonsterCharacter()
{
	// Set this character to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

	DestroyDelay = 5.0f;

	StatComponent = CreateDefaultSubobject<UStatComponent>(TEXT("StatComponent"));
	StatComponent->SetIsReplicated(true);
	
	//TODO: 공톹 부분이니 Const Header같은거 만들어서 거기에 넣는다.
	Tags.Add("Monster");

	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
}

void APDMonsterCharacter::GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(APDMonsterCharacter, MonsterState);
	DOREPLIFETIME(APDMonsterCharacter, StatComponent);
}

// Called to bind functionality to input
void APDMonsterCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
}

void APDMonsterCharacter::SetMonsterState(EMonsterState NewState)
{
	MonsterState = NewState;
	
	if (EMonsterState::Death == MonsterState)
	{
		UCapsuleComponent* Capsule = GetCapsuleComponent();
		JASSERT(IsValid(Capsule), "CapsuleComponent is null");

		Capsule->SetCollisionProfileName(TEXT("DeadMonster"));
	}
}

EMonsterState APDMonsterCharacter::GetMonsterState() const
{
	return MonsterState;
}

int APDMonsterCharacter::RollDropCoin() const
{
	FMonsterData* MonsterData 
		= MonsterDataTableRowHandle.GetRow<FMonsterData>("APDMonsterCharacter::RollDropCoin");
	
	return FMath::RandRange(MonsterData->MinCoin, MonsterData->MaxCoin);
}

void APDMonsterCharacter::TryToDestroy()
{
	if (!HasAuthority())
	{
		return;
	}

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
		JLog("TakeDamage called on non-authority actor: %s", *GetName());
		return -1.0f;
	}

	Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);

	//TODO: 아래의 부분은 특수한 객체들만 사용하기에 다른 자식클래스를 만들어야 한다.
	float Defense = StatComponent->GetFloatStatValue(EStatKey::Defense);
	float RealDamage = FIngameUtility::CalculateCommonRealDamage(DamageAmount, Defense);
	if (RealDamage > 0)
	{
		float NewHp = StatComponent->AddFloatStatValue(EStatKey::Hp, -RealDamage);

		APDAiController* AIController = GetController<APDAiController>();

		UAIPerceptionComponent* PerceptionComponent = AIController->GetAIPerceptionComponent();

		UAISenseConfig* Config = PerceptionComponent->GetSenseConfig(
			UAISense::GetSenseID<UAISense_Damage>());

		UAISenseConfig_Damage* DamageConfig = Cast<UAISenseConfig_Damage>(Config);

		UAISense_Damage::ReportDamageEvent(
			GetWorld()
			, this
			, EventInstigator
			, RealDamage
			, EventInstigator->GetPawn()->GetActorLocation()
			, GetActorLocation()
			, TEXT("ATTACK"));

		APDGameModeBase* GameMode = GetWorld()->GetAuthGameMode<APDGameModeBase>();
		JASSERT_RETURN(IsValid(GameMode), -1.0f
			, "GameMode should not be null");

		if (NewHp <= 0.0f)
		{
			SetMonsterState(EMonsterState::Death);

			GetWorld()->GetTimerManager().SetTimer(
				DestroyTimerHandle
				, this
				, &APDMonsterCharacter::TryToDestroy
				, DestroyDelay
				, false
			);

			APlayerController* PC = Cast<APlayerController>(EventInstigator);
			if (IsValid(PC))
			{
				GameMode->NotifyMonsterDied(this, PC);
			}
		}
	}

	return RealDamage;
}

#if WITH_EDITOR
void APDMonsterCharacter::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);
	
	const FName PropertyName =
	PropertyChangedEvent.GetMemberPropertyName();

	if (PropertyName ==
		GET_MEMBER_NAME_CHECKED(APDMonsterCharacter, MonsterDataTableRowHandle))
	{
		StatComponent->ClearAllStats();
		
		FMonsterData* MonsterDataTable 
			= MonsterDataTableRowHandle.GetRow<FMonsterData>("APDMonsterCharacter::APDMonsterCharacter");	
		
		StatComponent->CreateNewFloatStat(
			EStatKey::Attack
			, MonsterDataTable->Attack
			, 0.0f
			, FLT_MAX);
		
		StatComponent->CreateNewFloatStat(
			EStatKey::Defense
			, MonsterDataTable->Defense
			, 0.0f
			, FLT_MAX);
		
		StatComponent->CreateNewFloatStat(
			EStatKey::Hp
			, MonsterDataTable->Hp
			, 0.0f
			, MonsterDataTable->Hp);
	}
}
#endif
