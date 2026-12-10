#include "FireballProjectile.h"

#include "../../Turn/TurnComponent.h"
#include "../Defense/CombatParryComponent.h"
#include "../Feedback/CombatHitFeedback.h"
#include "AbilitySystemComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	constexpr float FireballRadius = 16.f;
	constexpr float FireballSpeed = 1250.f;
}

AFireballProjectile::AFireballProjectile()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
	InitialLifeSpan = 3.f;

	Orb = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Orb"));
	SetRootComponent(Orb);
	Orb->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Orb->SetCastShadow(false);
	static const ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	Orb->SetStaticMesh(Sphere.Object);
	Orb->SetWorldScale3D(FVector(FireballRadius / 50.f));

	auto* Light = CreateDefaultSubobject<UPointLightComponent>(TEXT("Glow"));
	Light->SetupAttachment(Orb);
	Light->SetLightColor(FLinearColor(1.f, 0.23f, 0.03f));
	Light->SetIntensity(1800.f);
	Light->SetAttenuationRadius(240.f);
	Light->SetCastShadows(false);
}

void AFireballProjectile::Launch(UAbilitySystemComponent& Source, UTurnComponent& InTurn, const FVector& TargetPoint,
	FGameplayEffectSpecHandle InDamage, UMaterialInterface* Material)
{
	SourceAbilitySystem = &Source;
	Turn = &InTurn;
	TurnNumber = InTurn.GetTurnNumber();
	Damage = MoveTemp(InDamage);
	Velocity = (TargetPoint - GetActorLocation()).GetSafeNormal() * FireballSpeed;
	if (Material)
	{
		Orb->SetMaterial(0, Material);
	}
	SetActorTickEnabled(true);
}

void AFireballProjectile::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	UAbilitySystemComponent* Source = SourceAbilitySystem.Get();
	UTurnComponent* CurrentTurn = Turn.Get();
	if (!Source || !CurrentTurn || CurrentTurn->GetTurnNumber() != TurnNumber
		|| CurrentTurn->GetActiveParticipant() != GetOwner() || !Damage.IsValid())
	{
		Destroy();
		return;
	}

	const FVector Start = GetActorLocation();
	const FVector End = Start + Velocity * DeltaTime;
	FCollisionQueryParams Query(SCENE_QUERY_STAT(Fireball), false, GetOwner());
	Query.AddIgnoredActor(this);
	FCollisionObjectQueryParams Objects(ECC_WorldStatic);
	Objects.AddObjectTypesToQuery(ECC_Pawn);
	FHitResult Hit;
	if (!GetWorld()->SweepSingleByObjectType(Hit, Start, End, FQuat::Identity, Objects,
		FCollisionShape::MakeSphere(FireballRadius), Query))
	{
		SetActorLocation(End);
		return;
	}

	AActor* Victim = Hit.GetActor();
	if (IsValid(Victim) && CurrentTurn->GetParticipants().Contains(Victim))
	{
		if (UAbilitySystemComponent* Target = Victim->FindComponentByClass<UAbilitySystemComponent>())
		{
			Damage.Data->GetContext().AddHitResult(Hit);
			Damage.Data->AddDynamicAssetTag(TAG_Combat_Damage_Parryable);
			Source->ApplyGameplayEffectSpecToTarget(*Damage.Data, Target);
			UCombatHitFeedback::PlayHitCameraShake(GetOwner(), Victim);
		}
	}
	Destroy();
}
