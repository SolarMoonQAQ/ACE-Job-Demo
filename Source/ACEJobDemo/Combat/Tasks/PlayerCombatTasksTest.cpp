#if WITH_DEV_AUTOMATION_TESTS

#include "../Boss/BossTurnComponent.h"
#include "../CombatActionComponent.h"
#include "../CombatAttributeSet.h"
#include "../../Encounter/EncounterLibrary.h"
#include "../../Encounter/EncounterPositionComponent.h"
#include "../../Turn/TurnComponent.h"
#include "AbilitySystemComponent.h"
#include "Engine/Engine.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlayerCombatTasksTest, "ACEJobDemo.Combat.PlayerAbilityTasks",
	EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

DEFINE_LATENT_AUTOMATION_COMMAND_ONE_PARAMETER(FObservePlayerCombatTasks, TFunction<bool()>, Poll);
bool FObservePlayerCombatTasks::Update()
{
	return Poll();
}

bool FPlayerCombatTasksTest::RunTest(const FString& Parameters)
{
	UWorld* World = nullptr;
	for (const FWorldContext& Context : GEngine->GetWorldContexts())
	{
		if (Context.WorldType == EWorldType::Game)
		{
			World = Context.World();
			break;
		}
	}
	if (!TestNotNull(TEXT("Standalone TurnDemo world"), World))
	{
		return false;
	}
	APlayerController* Controller = World->GetFirstPlayerController();
	APawn* Player = Controller ? Controller->GetPawn() : nullptr;
	AActor* Boss = nullptr;
	for (AActor* Actor : TActorRange<AActor>(World))
	{
		if (Actor->FindComponentByClass<UBossTurnComponent>())
		{
			Boss = Actor;
			break;
		}
	}
	if (!TestNotNull(TEXT("Player"), Player) || !TestNotNull(TEXT("Boss"), Boss))
	{
		return false;
	}
	auto* Actions = Player->FindComponentByClass<UCombatActionComponent>();
	auto* System = Player->FindComponentByClass<UAbilitySystemComponent>();
	auto* TargetSystem = Boss->FindComponentByClass<UAbilitySystemComponent>();
	if (!TestNotNull(TEXT("Combat actions"), Actions) || !TestNotNull(TEXT("Player GAS"), System)
		|| !TestNotNull(TEXT("Boss GAS"), TargetSystem))
	{
		return false;
	}
	auto* Turn = NewObject<UTurnComponent>(Player);
	Turn->RegisterComponent();
	if (!TestTrue(TEXT("Start encounter"), UEncounterLibrary::StartEncounter(Turn, {Player, Boss})))
	{
		return false;
	}

	const auto* Position = Player->FindComponentByClass<UEncounterPositionComponent>();
	const auto Sword = LoadClass<UGameplayAbility>(nullptr, TEXT("/Game/Demo/Combat/BP_SwordAttack.BP_SwordAttack_C"));
	const auto Fireball = LoadClass<UGameplayAbility>(nullptr, TEXT("/Game/Demo/Combat/Fireball/BP_Fireball.BP_Fireball_C"));
	const auto* SwordSpec = System->FindAbilitySpecFromClass(Sword);
	const auto* FireballSpec = System->FindAbilitySpecFromClass(Fireball);
	if (!TestNotNull(TEXT("Sword spec"), SwordSpec) || !TestNotNull(TEXT("Fireball spec"), FireballSpec))
	{
		return false;
	}
	const auto SwordHandle = SwordSpec->Handle;
	const auto FireballHandle = FireballSpec->Handle;
	const auto Points = UCombatAttributeSet::GetActionPointsAttribute();
	const auto Health = UCombatAttributeSet::GetHealthAttribute();
	const float InitialAP = System->GetNumericAttribute(Points);
	const float InitialBossHealth = TargetSystem->GetNumericAttribute(Health);
	const double StartTime = World->GetTimeSeconds() + .2;
	const double Deadline = World->GetTimeSeconds() + 15.;
	enum class EStage { StartSword, WaitForSword, StartFireball, WaitForFireball };
	ADD_LATENT_AUTOMATION_COMMAND(FObservePlayerCombatTasks(([=, this, Stage = EStage::StartSword, bSawSword = false,
		BossHealthBeforeFireball = 0.f, ReturnTime = 0.]() mutable
	{
		if (World->GetTimeSeconds() > Deadline)
		{
			AddError(TEXT("Player skill tasks did not finish"));
			Turn->Stop();
			return true;
		}
		switch (Stage)
		{
		case EStage::StartSword:
			if (World->GetTimeSeconds() < StartTime)
			{
				return false;
			}
			{
				const FVector BossLocation = Boss->GetActorLocation();
				Boss->SetActorLocation(BossLocation + FVector(100000., 0., 0.), false, nullptr, ETeleportType::TeleportPhysics);
				Actions->TryActivateAbilityOnTarget(Sword, Boss);
				Boss->SetActorLocation(BossLocation, false, nullptr, ETeleportType::TeleportPhysics);
				const auto* FailedSpec = System->FindAbilitySpecFromHandle(SwordHandle);
				TestFalse(TEXT("Unreachable approach ends the ability"), FailedSpec && FailedSpec->IsActive());
				TestFalse(TEXT("Unreachable approach releases turn lock"), Turn->IsTurnEndBlocked());
				TestEqual(TEXT("Unreachable approach does not spend AP"), System->GetNumericAttribute(Points), InitialAP);
			}
			if (!TestTrue(TEXT("Sword1 activation"), Actions->TryActivateAbilityOnTarget(Sword, Boss)))
			{
				Turn->Stop();
				return true;
			}
			TestTrue(TEXT("Sword movement locks end turn"), Turn->IsTurnEndBlocked());
			Stage = EStage::WaitForSword;
			return false;
		case EStage::WaitForSword:
			if (const auto* Spec = System->FindAbilitySpecFromHandle(SwordHandle); Spec && Spec->IsActive())
			{
				bSawSword |= System->GetCurrentMontage() != nullptr;
				return false;
			}
			TestTrue(TEXT("Sword montage played after approach"), bSawSword);
			TestFalse(TEXT("Sword return releases end turn"), Turn->IsTurnEndBlocked());
			TestEqual(TEXT("Sword commits one AP"), System->GetNumericAttribute(Points), InitialAP - 1.f);
			ReturnTime = World->GetTimeSeconds() + .15;
			Stage = EStage::StartFireball;
			return false;
		case EStage::StartFireball:
			if (World->GetTimeSeconds() < ReturnTime)
			{
				return false;
			}
			TestTrue(TEXT("Sword returns player to station"),
				FVector::Dist2D(Player->GetActorLocation(), Position->GetStation().GetLocation()) < 8.);
			BossHealthBeforeFireball = TargetSystem->GetNumericAttribute(Health);
			TestTrue(TEXT("Sword notify events still apply damage"), BossHealthBeforeFireball < InitialBossHealth);
			if (!TestTrue(TEXT("Fireball activation"), Actions->TryActivateAbilityOnTarget(Fireball, Boss)))
			{
				Turn->Stop();
				return true;
			}
			Stage = EStage::WaitForFireball;
			return false;
		case EStage::WaitForFireball:
			if (const auto* Spec = System->FindAbilitySpecFromHandle(FireballHandle); Spec && Spec->IsActive())
			{
				return false;
			}
			TestEqual(TEXT("Fireball commits one AP"), System->GetNumericAttribute(Points), InitialAP - 2.f);
			TestTrue(TEXT("Fireball deals damage during the actor lifetime task"),
				TargetSystem->GetNumericAttribute(Health) < BossHealthBeforeFireball);
			Turn->Stop();
			return true;
		}
		return true;
	})));
	return true;
}

#endif
