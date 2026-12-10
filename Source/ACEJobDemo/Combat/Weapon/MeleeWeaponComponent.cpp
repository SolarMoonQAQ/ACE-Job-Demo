#include "MeleeWeaponComponent.h"

#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/Actor.h"

void UMeleeWeaponComponent::BeginPlay()
{
	Super::BeginPlay();

	auto* Mesh = GetOwner()->FindComponentByClass<USkeletalMeshComponent>();
	if (!Mesh || !WeaponMesh || !Mesh->DoesSocketExist(GripSocket))
	{
		return;
	}

	CharacterMesh = Mesh;
	WeaponVisual = NewObject<UStaticMeshComponent>(GetOwner(), NAME_None, RF_Transient);
	WeaponVisual->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	WeaponVisual->SetGenerateOverlapEvents(false);
	WeaponVisual->SetCanEverAffectNavigation(false);
	WeaponVisual->SetStaticMesh(WeaponMesh);
	WeaponVisual->SetupAttachment(Mesh, GripSocket);
	WeaponVisual->SetRelativeTransform(GripTransform);
	WeaponVisual->RegisterComponent();
}

void UMeleeWeaponComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (WeaponVisual)
	{
		WeaponVisual->DestroyComponent();
		WeaponVisual = nullptr;
	}
	CharacterMesh.Reset();
	Super::EndPlay(EndPlayReason);
}

bool UMeleeWeaponComponent::GetBlade(FMeleeBlade& Blade) const
{
	const USkeletalMeshComponent* Mesh = CharacterMesh.Get();
	if (!Mesh || !WeaponVisual)
	{
		return false;
	}

	const FTransform BladeToWorld = WeaponVisual->GetRelativeTransform() * Mesh->GetSocketTransform(GripSocket);
	Blade.Heel = BladeToWorld.TransformPosition(BladeHeel);
	Blade.Tip = BladeToWorld.TransformPosition(BladeTip);
	return true;
}
