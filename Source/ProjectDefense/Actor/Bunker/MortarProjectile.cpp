
#include "Actor/Bunker/MortarProjectile.h"
#include "MortarProjectile.h"

#include "Components/SphereComponent.h"
#include "GameFramework/ProjectileMovementComponent.h"

#include "Actor/Bunker/Mortar.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/DamageEvents.h"
#include "Monster/Character/PDMonsterCharacter.h"
#include "Player/Character/PDPlayerCharacter.h"
#include "Engine/OverlapResult.h"
#include "Sound/SoundBase.h"
#include "Particles/ParticleSystem.h"

AMortarProjectile::AMortarProjectile()
{
	bReplicates = true;
	SetReplicateMovement(true);
	InitialLifeSpan = 8.0f;

	Collision = CreateDefaultSubobject<USphereComponent>(TEXT("Collision"));
	SetRootComponent(Collision);

	Collision->InitSphereRadius(12.0f);
	Collision->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Collision->SetCollisionResponseToAllChannels(ECR_Ignore);
	Collision->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Block);

	ProjectileMovement = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("ProjectileMovement"));
	ProjectileMovement->SetUpdatedComponent(Collision);
	ProjectileMovement->InitialSpeed = 1800.0f;
	ProjectileMovement->Velocity = FVector::ForwardVector;
	ProjectileMovement->bInitialVelocityInLocalSpace = true;
	ProjectileMovement->ProjectileGravityScale = 1.0f;
	ProjectileMovement->bRotationFollowsVelocity = true;
	ProjectileMovement->bShouldBounce = false;

	ProjectileMovement->OnProjectileStop.AddDynamic(this, &AMortarProjectile::HandleImpact);
}

void AMortarProjectile::BeginPlay()
{
	Super::BeginPlay();

	if (!HasAuthority())
	{
		ProjectileMovement->Deactivate();
		Collision->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		return;
	}

	// 박격포와 벙커는 충돌 무시
	if (AActor* Mortar = GetOwner())
	{
		Collision->IgnoreActorWhenMoving(Mortar, true);

		if (AActor* Bunker = Mortar->GetOwner())
		{
			Collision->IgnoreActorWhenMoving(Bunker, true);
		}
	}
}

void AMortarProjectile::HandleImpact(const FHitResult& Hit)
{
	if (!HasAuthority() || !Hit.bBlockingHit)
	{
		return;
	}

	TArray<FOverlapResult> Hits;
	FCollisionQueryParams QueryParams;
	QueryParams.AddIgnoredActor(this);

	FCollisionObjectQueryParams ObjectTypes;
	ObjectTypes.AddObjectTypesToQuery(ECC_Pawn);

	// 폭발 범위(BlastRadius) 만큼 overlap 감지
	GetWorld()->OverlapMultiByObjectType(Hits, Hit.ImpactPoint, FQuat::Identity, ObjectTypes, FCollisionShape::MakeSphere(BlastRadius), QueryParams);

	AController* InstigatorController = GetInstigatorController();

	// 중복 대미지 방지를 위한 set
	TSet<AActor*> DamagedActors;

	// overlap 된 pawn(monster, player)에게 대미지 주기
	for (const FOverlapResult& Overlap : Hits)
	{
		AActor* Target = Overlap.GetActor();
		if (!IsValid(Target) || DamagedActors.Contains(Target))
		{
			continue;
		}

		float Damage = 0.0f;

		if (Target->IsA<APDMonsterCharacter>())
		{
			Damage = MonsterDamage;
		}
		else if (Target->IsA<APDPlayerCharacter>())
		{
			Damage = PlayerDamage;
		}

		if (Damage > 0.0f)
		{
			DamagedActors.Add(Target);
			UGameplayStatics::ApplyDamage(Target, Damage, InstigatorController, this, UDamageType::StaticClass());
		}
	}

	if (AMortar* Mortar = Cast<AMortar>(GetOwner()))
	{
		Mortar->MulticastRPCPlayImpactFX(Hit.ImpactPoint, Hit.ImpactNormal);
	}


	Destroy();
}

