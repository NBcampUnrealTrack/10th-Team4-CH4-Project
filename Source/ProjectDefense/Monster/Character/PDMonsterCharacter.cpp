#include "PDMonsterCharacter.h"

#include "IngameTags.h"
#include "IngameUtility.h"
#include "JUtility.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "Net/UnrealNetwork.h"
#include "CommonComponents/StatComponent.h"
#include "CommonComponents/StatKey.h"
#include "DynamicMesh/DynamicMesh3.h"
#include "Engine/DamageEvents.h"
#include "Engine/OverlapResult.h"
#include "Kismet/GameplayStatics.h"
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
	StatComponent->CreateNewFloatStat(EStatKey::Hp, 100.0f, 0.0f, 100.0f);
	StatComponent->CreateNewFloatStat(EStatKey::Defense, 0.0f, 0.0f, 100.0f);
	StatComponent->CreateNewFloatStat(EStatKey::Attack, 10.0f, 0.0f, 100.0f);
	
	StatComponent->SetIsReplicated(true);
	
	//TODO: 공톹 부분이니 Const Header같은거 만들어서 거기에 넣는다.
	Tags.Add("Monster");
}

void APDMonsterCharacter::GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	
	DOREPLIFETIME(APDMonsterCharacter, MonsterState);
	DOREPLIFETIME(APDMonsterCharacter, StatComponent);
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

void APDMonsterCharacter::OnAttackNotify()
{
	if (!HasAuthority())
	{
		return;
	}
	
	//get target from blackboard
	APDAiController* AIController = GetController<APDAiController>();
	JASSERT(IsValid(AIController), "AIController should not be null");
	
	UBlackboardComponent* BlackboardComponent = AIController->GetBlackboardComponent();
	//TargetActor(bbkey) should be const or constexpr
	UObject* Target = BlackboardComponent->GetValueAsObject("TargetActor");
	AActor* TargetActor = Cast<AActor>(Target);
	
	DrawDebugSphere(
		GetWorld()
		, GetActorLocation()
		, AttackSphereRadius
		, 32
		, FColor::Red
		, false
		, 1.0f);
	
	TargetActor->radius
	
	float SqrDistance = FVector::DistSquared(TargetActor->GetActorLocation(), GetActorLocation());
	if (SqrDistance > FMath::Square(AttackSphereRadius))
	{
		JLog("Target is out of range: %s", *TargetActor->GetName());
		return;
	}
	
	UGameplayStatics::ApplyDamage(
		TargetActor
		, StatComponent->GetFloatStatValue(EStatKey::Attack)
		, AIController
		, this
		, nullptr);
	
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
		
		if ( NewHp <= 0.0f)
		{
			MonsterState = EMonsterState::Death;
		
			GetWorld()->GetTimerManager().SetTimer(
				DestroyTimerHandle
				, this
				, &APDMonsterCharacter::DestroyWithDestory
				, DestroyDelay
				, false
			);
		}
	}
	
	return RealDamage;
}
