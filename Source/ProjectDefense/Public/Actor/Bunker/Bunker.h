// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interaction/AliveStateInterface.h"
#include "Context/ItemContext.h"
#include "Bunker.generated.h"

DECLARE_MULTICAST_DELEGATE(FOnDamaged)
DECLARE_MULTICAST_DELEGATE(FOnFixed)
DECLARE_MULTICAST_DELEGATE(FOnHealthChanged)
DECLARE_MULTICAST_DELEGATE(FOnInstalledMortarChanged);

enum class EStatKey : uint8;
class USceneComponent;
class UBoxComponent;
class UStatComponent;
class AMortar;

UENUM(BlueprintType)
enum class EBunkerState : uint8
{
	Preserved,
	Destroyed
};

UCLASS()
class PROJECTDEFENSE_API ABunker : public AActor, public IAliveStateInterface
{
	GENERATED_BODY()

public:
	ABunker();

public:
	// IAliveStateInterface을(를) 통해 상속됨
	virtual bool IsAlive() override;

public:
	UFUNCTION(BlueprintCallable)
	float GetBunkerHealth() const;
	UFUNCTION(BlueprintCallable)
	float GetBunkerMaxHealth() const;

	float GetBunkerDefense() const;

	void SetBunkerMaxHealth(float InBunkerMaxHealth);

	void SetBunkerDefense(float InBunkerDefense);

	EBunkerState GetBunkerState() const;

	void ApplyBunkerStat(EBunkerStatType BunkerStatType, float Amount);

public:
	FOnDamaged OnDamaged;
	FOnFixed OnFixed;
	FOnHealthChanged OnHealthChanged;

protected:
	virtual void BeginPlay() override;

	virtual void GetLifetimeReplicatedProps(TArray< FLifetimeProperty >& OutLifetimeProps) const;

	virtual float TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent, class AController* EventInstigator, AActor* DamageCauser) override;

	void HandleStatChanged(EStatKey StatKey, float NewValue);
	
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

protected:

	UPROPERTY(EditAnywhere)
	TObjectPtr<USceneComponent> Scene;

	UPROPERTY(EditAnywhere)
	TObjectPtr<USceneComponent> MortarAttachPoint;

	UPROPERTY(EditAnywhere)
	TObjectPtr<UBoxComponent> Box;

	UPROPERTY(BlueprintReadOnly, Replicated, Category = "Bunker|Spec")
	TObjectPtr<UStatComponent> StatComponent;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bunker|Spec")
	float BunkerHp = 100.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bunker|Spec")
	float BunkerDefense = 0.f;

	UPROPERTY(BlueprintReadOnly, Replicated, Category = "Bunker|State")
	EBunkerState BunkerState = EBunkerState::Preserved;

protected:

	UFUNCTION()
	void OnOverlapBegin(
		UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex,
		bool bFromSweep, const FHitResult& SweepResult);

#pragma region Mortar
	// 박격포 관련
public:
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly)
	void InstallMortar();

	UFUNCTION(BlueprintCallable)
	AMortar* GetInstalledMortar() const { return InstalledMortar.Get(); }

	FOnInstalledMortarChanged OnInstalledMortarChanged;

private:
	UPROPERTY(EditDefaultsOnly, Category = "Bunker|Mortar")
	TSubclassOf<AMortar> MortarClass;

	UPROPERTY(ReplicatedUsing = OnRep_InstalledMortar)
	TObjectPtr<AMortar> InstalledMortar = nullptr;

	UFUNCTION()
	void OnRep_InstalledMortar();

#pragma endregion

};
