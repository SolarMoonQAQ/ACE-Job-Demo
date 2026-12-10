#include "CombatHitFeedback.h"

#include "../Weapon/MeleeWeaponComponent.h"
#include "Camera/CameraShakeBase.h"
#include "Camera/PlayerCameraManager.h"
#include "CombatHitCameraShake.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Particles/ParticleSystem.h"
#include "Sound/SoundBase.h"

namespace
{
	constexpr float AttackerShakeScale = 1.f;
	constexpr float VictimShakeScale = 1.f;
}

void UCombatHitFeedback::PlayParryImpact(const AActor& Defender, const AActor& Attacker, const FHitResult* Hit,
	UParticleSystem* Sparks, USoundBase* Clang)
{
	UWorld* World = Defender.GetWorld();
	if (!World || World->GetNetMode() == NM_DedicatedServer || (!Sparks && !Clang))
	{
		return;
	}

	FVector Normal = Hit ? FVector(Hit->ImpactNormal).GetSafeNormal() : FVector::ZeroVector;
	if (Normal.IsNearlyZero())
	{
		Normal = (Attacker.GetActorLocation() - Defender.GetActorLocation()).GetSafeNormal();
	}
	FVector Location = Hit ? FVector(Hit->bStartPenetrating ? Hit->Location : Hit->ImpactPoint)
		: Defender.GetActorLocation() + Defender.GetActorForwardVector() * 45.f + FVector(0., 0., 30.);
	FMeleeBlade Blade;
	if (const auto* Weapon = Defender.FindComponentByClass<UMeleeWeaponComponent>(); Weapon && Weapon->GetBlade(Blade))
	{
		const FVector Contact = FMath::ClosestPointOnSegment(Location, Blade.Heel, Blade.Tip);
		if (FVector::DistSquared(Contact, Location) <= FMath::Square(55.))
		{
			Location = Contact;
		}
	}

	if (Sparks)
	{
		UGameplayStatics::SpawnEmitterAtLocation(World, Sparks, FTransform(Normal.Rotation(), Location));
	}
	if (Clang)
	{
		UGameplayStatics::SpawnSoundAtLocation(World, Clang, Location);
	}
}

void UCombatHitFeedback::PlayHitCameraShake(AActor* Attacker, AActor* Victim)
{
	if (Attacker == Victim)
	{
		return;
	}

	const TSubclassOf<UCameraShakeBase> ShakeClass = UCombatHitCameraShake::StaticClass();
	PlayCameraShakeForActor(Attacker, ShakeClass, AttackerShakeScale);
	PlayCameraShakeForActor(Victim, ShakeClass, VictimShakeScale);
}

void UCombatHitFeedback::PlayCameraShakeForActor(const AActor* Actor, TSubclassOf<UCameraShakeBase> ShakeClass,
	float Scale)
{
	APlayerController* Player = FindPlayerController(Actor);
	if (!Player || !ShakeClass)
	{
		return;
	}

	if (Player->IsLocalController())
	{
		if (APlayerCameraManager* CameraManager = Player->PlayerCameraManager)
		{
			CameraManager->StartCameraShake(ShakeClass, Scale);
		}
	}
	else if (Player->GetNetMode() != NM_Client)
	{
		Player->ClientStartCameraShake(ShakeClass, Scale);
	}
}

APlayerController* UCombatHitFeedback::FindPlayerController(const AActor* Actor)
{
	if (!IsValid(Actor))
	{
		return nullptr;
	}
	if (const APawn* Pawn = Cast<APawn>(Actor))
	{
		if (APlayerController* Player = Cast<APlayerController>(Pawn->GetController()))
		{
			return Player;
		}
	}
	return Cast<APlayerController>(Actor->GetInstigatorController());
}
