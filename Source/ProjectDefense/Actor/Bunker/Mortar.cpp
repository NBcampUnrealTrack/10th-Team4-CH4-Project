
#include "Actor/Bunker/Mortar.h"

#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "Net/UnrealNetwork.h"
#include "Actor/Bunker/MortarProjectile.h"
#include "TimerManager.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "Particles/ParticleSystem.h"

AMortar::AMortar()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;
	bAlwaysRelevant = true;

	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));

	TurretPivot = CreateDefaultSubobject<USceneComponent>(TEXT("TurretPivot"));
	TurretPivot->SetupAttachment(GetRootComponent());

	Muzzle = CreateDefaultSubobject<USceneComponent>(TEXT("Muzzle"));
	Muzzle->SetupAttachment(TurretPivot);
}

void AMortar::BeginPlay()
{
	Super::BeginPlay();

	if (HasAuthority())
	{
		MortarState.AmmoCount = FMath::Max(0, InitialAmmo);
	}
}

void AMortar::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AMortar, MortarState);
}

bool AMortar::TryUseMortar()
{
	if (!HasAuthority() || MortarState.AmmoCount <= 0)
	{
		return false;
	}

	if (!ProjectileClass || GetWorldTimerManager().IsTimerActive(VolleyTimerHandle))
	{
		return false;
	}

	const AGameStateBase* GameState = GetWorld()->GetGameState();
	if (!GameState)
	{
		return false;
	}

	// 쿨타임이 아직 안 됐다면 return
	const double Now = GameState->GetServerWorldTimeSeconds();
	if (Now < MortarState.ReadyAtServerTime)
	{
		UE_LOG(LogTemp, Log, TEXT("박격포 사용 거절. 쿨타임: %.2f"), MortarState.ReadyAtServerTime - Now);
		return false;
	}

	// 탄 수와 다음 발사 가능 시간 변경
	--MortarState.AmmoCount;
	MortarState.ReadyAtServerTime = Now + FMath::Max(0.01f, CooldownSeconds);

	NextShotIndex = 0;

	// ShotInterval초 간격으로 4발 발사
	GetWorldTimerManager().SetTimer(VolleyTimerHandle, this, &AMortar::FireNextShot, ShotInterval, true);
	FireNextShot();

	OnMortarStateChanged.Broadcast();
	UE_LOG(LogTemp, Log, TEXT("박격포 사용 승인. 남은 탄: %d"), MortarState.AmmoCount);
	return true;
}

void AMortar::AddAmmo(int32 Amount)
{
	if (!HasAuthority() || Amount <= 0)
	{
		return;
	}

	MortarState.AmmoCount += Amount;

	OnMortarStateChanged.Broadcast();
}

void AMortar::MulticastRPCPlayShotFX_Implementation(FVector Location, FRotator Rotation, float ShotTurretYaw)
{
	if (GetNetMode() == NM_DedicatedServer)
	{
		return;
	}

	TurretPivot->SetRelativeRotation(FRotator(0.0f, ShotTurretYaw, 0.0f));

	if (ShotEffect)
	{
		UGameplayStatics::SpawnEmitterAtLocation(GetWorld(), ShotEffect.Get(), Location, Rotation, FVector(ShotEffectScale));
	}

	if (ShotSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, ShotSound, Location);
	}
}

void AMortar::MulticastRPCPlayImpactFX_Implementation(FVector Location, FVector Normal)
{
	if (GetNetMode() == NM_DedicatedServer)
	{
		return;
	}

	const FRotator ImpactRotation = Normal.Rotation();

	if (ImpactEffect)
	{
		UGameplayStatics::SpawnEmitterAtLocation(GetWorld(), ImpactEffect.Get(), Location, ImpactRotation, FVector(ImpactEffectScale));
	}

	if (ImpactSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, ImpactSound, Location);
	}
}


void AMortar::OnRep_MortarState()
{
	OnMortarStateChanged.Broadcast();
}

void AMortar::OnRep_TurretYaw()
{
	TurretPivot->SetRelativeRotation(FRotator(0.0f, TurretYaw, 0.0f));
}

void AMortar::FireNextShot()
{
	// 터렛 방향 회전
	TurretYaw = FRotator::ClampAxis(TurretYaw + 90.0f);
	OnRep_TurretYaw();

	// 탄 위치, 발사각, 회전값
	const FVector SpawnLocation = Muzzle->GetComponentLocation();
	const float ShotYaw = TurretPivot->GetComponentRotation().Yaw;
	const FRotator LaunchRotation(LaunchPitch, ShotYaw, 0.0f);

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = this;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	// 탄 생성
	AMortarProjectile* Projectile = GetWorld()->SpawnActor<AMortarProjectile>(ProjectileClass, SpawnLocation, LaunchRotation, SpawnParams);

	// 탄 이펙트 생성
	if (IsValid(Projectile))
	{
		MulticastRPCPlayShotFX(SpawnLocation, LaunchRotation, TurretYaw);
	}

	// 4방향으로 모두 발사하면 종료
	++NextShotIndex;
	if (NextShotIndex >= 4)
	{
		GetWorldTimerManager().ClearTimer(VolleyTimerHandle);
	}
}

