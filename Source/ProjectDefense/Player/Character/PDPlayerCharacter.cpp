// Fill out your copyright notice in the Description page of Project Settings.


#include "Player/Character/PDPlayerCharacter.h"

// Sets default values
APDPlayerCharacter::APDPlayerCharacter()
{
 	// Set this character to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

}

// Called when the game starts or when spawned
void APDPlayerCharacter::BeginPlay()
{
	Super::BeginPlay();
	
}

// Called every frame
void APDPlayerCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

// Called to bind functionality to input
void APDPlayerCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

}

