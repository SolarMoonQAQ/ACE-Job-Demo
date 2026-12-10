#include "EnemyHealthBarComponent.h"

#include "EnemyHealthBarWidget.h"
#include "../../Combat/CombatAttributeSet.h"
#include "../../Turn/TurnComponent.h"
#include "AbilitySystemComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Actor.h"

UEnemyHealthBarComponent::UEnemyHealthBarComponent()
{
	SetWidgetSpace(EWidgetSpace::Screen);
	SetDrawSize(FVector2D(132., 34.));
	SetPivot(FVector2D(.5, 1.));
	SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SetVisibility(false);
}

void UEnemyHealthBarComponent::BeginPlay()
{
	Super::BeginPlay();
	Mesh = GetOwner()->FindComponentByClass<USkeletalMeshComponent>();
	if (Mesh.IsValid())
	{
		AddTickPrerequisiteComponent(Mesh.Get());
	}

	AbilitySystem = GetOwner()->FindComponentByClass<UAbilitySystemComponent>();
	if (auto* System = AbilitySystem.Get())
	{
		System->GetGameplayAttributeValueChangeDelegate(UCombatAttributeSet::GetHealthAttribute())
			.AddUObject(this, &UEnemyHealthBarComponent::OnHealthChanged);
		System->GetGameplayAttributeValueChangeDelegate(UCombatAttributeSet::GetMaxHealthAttribute())
			.AddUObject(this, &UEnemyHealthBarComponent::OnHealthChanged);
	}
	RefreshHealth();
}

void UEnemyHealthBarComponent::EndPlay(const EEndPlayReason::Type Reason)
{
	if (auto* System = AbilitySystem.Get())
	{
		System->GetGameplayAttributeValueChangeDelegate(UCombatAttributeSet::GetHealthAttribute()).RemoveAll(this);
		System->GetGameplayAttributeValueChangeDelegate(UCombatAttributeSet::GetMaxHealthAttribute()).RemoveAll(this);
	}
	SetTurnComponent(nullptr);
	Super::EndPlay(Reason);
}

void UEnemyHealthBarComponent::SetTurnComponent(UTurnComponent* InTurn)
{
	if (auto* Previous = Turn.Get())
	{
		Previous->OnTurnChanged.RemoveDynamic(this, &UEnemyHealthBarComponent::RefreshHealth);
	}
	Turn = InTurn;
	if (InTurn)
	{
		InTurn->OnTurnChanged.AddUniqueDynamic(this, &UEnemyHealthBarComponent::RefreshHealth);
	}
	RefreshHealth();
}

void UEnemyHealthBarComponent::OnHealthChanged(const FOnAttributeChangeData& Change)
{
	RefreshHealth();
}

void UEnemyHealthBarComponent::RefreshHealth()
{
	const auto* System = AbilitySystem.Get();
	const float Health = System ? System->GetNumericAttribute(UCombatAttributeSet::GetHealthAttribute()) : 0.f;
	const float MaxHealth = System ? System->GetNumericAttribute(UCombatAttributeSet::GetMaxHealthAttribute()) : 0.f;
	const bool bShowHealth = Turn.IsValid() && Turn->IsRunning() && Health > 0.f && MaxHealth > 0.f;
	SetVisibility(bShowHealth);

	if (bShowHealth)
	{
		UpdateAnchor();
		InitWidget();
	}
	if (auto* HealthWidget = Cast<UEnemyHealthBarWidget>(GetUserWidgetObject()))
	{
		HealthWidget->UpdateHealth(Health, MaxHealth);
	}
}

void UEnemyHealthBarComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* TickFunction)
{
	if (IsVisible())
	{
		if (Turn.IsValid())
		{
			UpdateAnchor();
		}
		else
		{
			RefreshHealth();
		}
	}
	Super::TickComponent(DeltaTime, TickType, TickFunction);
}

void UEnemyHealthBarComponent::UpdateAnchor()
{
	if (Mesh.IsValid() && Mesh->DoesSocketExist(HeadSocket))
	{
		SetWorldLocation(Mesh->GetSocketLocation(HeadSocket) + FVector(0., 0., HeadClearance));
	}
	else
	{
		FVector Center, Extent;
		GetOwner()->GetActorBounds(true, Center, Extent);
		SetWorldLocation(Center + FVector(0., 0., Extent.Z + HeadClearance));
	}
}
