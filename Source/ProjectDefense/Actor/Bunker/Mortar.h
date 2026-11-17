
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Mortar.generated.h"

USTRUCT()
struct FMortarState
{
	GENERATED_BODY()

	// 남은 탄 수
	UPROPERTY()
	int32 AmmoCount = 0;

	// 다음 발사 가능 시간
	UPROPERTY()
	double ReadyAtServerTime = 0.0;
};

class AMortarProjectile;
class USceneComponent;
class UParticleSystem;
class USoundBase;

DECLARE_MULTICAST_DELEGATE(FOnMortarStateChanged);

UCLASS()
class PROJECTDEFENSE_API AMortar : public AActor
{
	GENERATED_BODY()

public:
	AMortar();

protected:
	virtual void BeginPlay() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

public:
	// 탄이 발사 가능한지 확인하고 발사
	UFUNCTION(BlueprintCallable)
	bool TryUseMortar();

	// 탄 추가
	void AddAmmo(int32 Amount);

	// 남은 탄, 쿨타임 정보 반환
	const FMortarState& GetMortarState() const { return MortarState; }

	// 폭발 시 이펙트, 사운드 발동 함수
	UFUNCTION(NetMulticast, Unreliable)
	void MulticastRPCPlayImpactFX(FVector Location, FVector Normal);

private:
	// 발사 시 이펙트, 사운드 발동 함수
	UFUNCTION(NetMulticast, Unreliable)
	void MulticastRPCPlayShotFX(FVector Location, FRotator Rotation, float ShotTurretYaw);

	// 발사 했을 때 OnMortarStateChanged broadcast 하는 함수
	UFUNCTION()
	void OnRep_MortarState();

	// 터렛의 방향을 전환하는 함수
	UFUNCTION()
	void OnRep_TurretYaw();

	// 실제 발사 함수
	void FireNextShot();

public:
	// 탄을 발사했을 때 (남은 탄, 다음 발사 가능 시간이 변경되었을 때) broadcast
	FOnMortarStateChanged OnMortarStateChanged;

private:
	// 박격포 회전 중심점
	UPROPERTY(EditDefaultsOnly, Category = "Mortar", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USceneComponent> TurretPivot;

	// 탄이 나오는 포구 위치
	UPROPERTY(VisibleAnywhere, Category = "Mortar", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USceneComponent> Muzzle;

	// 한 번에 나가는 4발 사이의 간격
	UPROPERTY(EditDefaultsOnly, Category = "Mortar", meta = (ClampMin = "0.01"))
	float ShotInterval = 0.1f;

	// 위아래 발사각
	UPROPERTY(EditDefaultsOnly, Category = "Mortar", meta = (ClampMin = "1", ClampMax = "89"))
	float LaunchPitch = 55.0f;

	// 현재 박격포가 바라보는 방향
	UPROPERTY(ReplicatedUsing = OnRep_TurretYaw)
	float TurretYaw = 0.0f;

	// 기본 지급 탄 수
	UPROPERTY(EditDefaultsOnly, Category = "Mortar")
	int32 InitialAmmo = 2;

	// 발사 쿨타임
	UPROPERTY(EditDefaultsOnly, Category = "Mortar")
	float CooldownSeconds = 30.0f;

	// 현재 남은 탄과 쿨타임의 상태
	UPROPERTY(ReplicatedUsing = OnRep_MortarState)
	FMortarState MortarState;

	// 탄 클래스
	UPROPERTY(EditDefaultsOnly, Category = "Mortar")
	TSubclassOf<AMortarProjectile> ProjectileClass;

	FTimerHandle VolleyTimerHandle;
	int32 NextShotIndex = 0;

	// 발사 시에 나올 이펙트
	UPROPERTY(EditDefaultsOnly, Category = "Mortar|FX")
	TObjectPtr<UParticleSystem> ShotEffect;

	// 발사 시에 나올 이펙트 크기
	UPROPERTY(EditDefaultsOnly, Category = "Mortar|FX", meta = (ClampMin = "0.01"))
	float ShotEffectScale = 1.0f;

	// 발사 시에 나올 소리
	UPROPERTY(EditDefaultsOnly, Category = "Mortar|FX")
	TObjectPtr<USoundBase> ShotSound;

	// 폭발 시에 나올 이펙트
	UPROPERTY(EditDefaultsOnly, Category = "Mortar|FX")
	TObjectPtr<UParticleSystem> ImpactEffect;

	// 폭발 시에 나올 이펙트 크기
	UPROPERTY(EditDefaultsOnly, Category = "Mortar|FX", meta = (ClampMin = "0.01"))
	float ImpactEffectScale = 1.0f;

	// 폭발 시에 나올 소리
	UPROPERTY(EditDefaultsOnly, Category = "Mortar|FX")
	TObjectPtr<USoundBase> ImpactSound;

};
