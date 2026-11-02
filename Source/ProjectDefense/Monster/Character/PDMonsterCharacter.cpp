// Fill out your copyright notice in the Description page of Project Settings.


#include "PDMonsterCharacter.h"


// Sets default values
APDMonsterCharacter::APDMonsterCharacter()
{
	// Set this character to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;
}

// Called when the game starts or when spawned
void APDMonsterCharacter::BeginPlay()
{
	Super::BeginPlay();
	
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

