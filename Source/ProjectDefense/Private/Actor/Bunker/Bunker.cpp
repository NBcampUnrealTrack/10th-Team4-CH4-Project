// Fill out your copyright notice in the Description page of Project Settings.


#include "Actor/Bunker/Bunker.h"

#include "Components/SceneComponent.h"
#include "Components/BoxComponent.h"

#include "Core/GameModeBase/PDGameModeBase.h"

ABunker::ABunker()
{
	PrimaryActorTick.bCanEverTick = false;

	Scene = CreateDefaultSubobject<USceneComponent>(TEXT("Scene"));
	SetRootComponent(Scene);

	Box = CreateDefaultSubobject<UBoxComponent>(TEXT("Box"));
	Box->SetupAttachment(Scene);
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

