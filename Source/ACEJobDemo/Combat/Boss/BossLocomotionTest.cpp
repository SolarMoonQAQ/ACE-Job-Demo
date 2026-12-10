#if WITH_DEV_AUTOMATION_TESTS

#include "BossCombatAnimInstance.h"
#include "BossTurnComponent.h"
#include "../../Encounter/EncounterLibrary.h"
#include "../../Encounter/EncounterPositionComponent.h"
#include "../../Turn/TurnComponent.h"
#include "Animation/AnimMontage.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/Engine.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBossLocomotionTest, "ACEJobDemo.Combat.BossLocomotion",
	EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

DEFINE_LATENT_AUTOMATION_COMMAND_ONE_PARAMETER(FObserveBossTurn, TFunction<bool()>, Poll);
bool FObserveBossTurn::Update()
{
	return Poll();
}

bool FBossLocomotionTest::RunTest(const FString& Parameters)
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
	auto* Mesh = Boss->FindComponentByClass<USkeletalMeshComponent>();
	auto* Anim = Mesh ? Cast<UBossCombatAnimInstance>(Mesh->GetAnimInstance()) : nullptr;
	if (!TestNotNull(TEXT("Boss locomotion animation instance"), Anim))
	{
		return false;
	}
	Mesh->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
	auto* Turn = NewObject<UTurnComponent>(Player);
	Turn->RegisterComponent();
	if (!TestTrue(TEXT("Start encounter from the normal entry point"), UEncounterLibrary::StartEncounter(Turn, {Player, Boss})))
	{
		return false;
	}

	const auto* Position = Boss->FindComponentByClass<UEncounterPositionComponent>();
	const auto* PlayerPosition = Player->FindComponentByClass<UEncounterPositionComponent>();
	const auto* Moving = FindFProperty<FBoolProperty>(UBossCombatAnimInstance::StaticClass(), TEXT("bIsMoving"));
	const FTransform Station = Position->GetStation();
	const int32 Calf = Mesh->GetBoneIndex(TEXT("calf_l"));
	const FQuat IdleCalf = Mesh->GetBoneTransform(Calf, FTransform::Identity).GetRotation();
	const double Deadline = World->GetTimeSeconds() + 10.;
	const double PlacementReady = World->GetTimeSeconds() + .15;
	ADD_LATENT_AUTOMATION_COMMAND(FObserveBossTurn(([=, this, bStartedBossTurn = false, bMoved = false, bWalkPose = false,
		bApproachFacing = false, bSawMontage = false, bFacedTarget = false, AnimationSettleTime = 0.]() mutable
	{
		if (!bStartedBossTurn)
		{
			if (World->GetTimeSeconds() < PlacementReady)
			{
				return false;
			}
			TestTrue(TEXT("Mover stays at player combat station after physics runs"),
				FVector::Dist2D(PlayerPosition->GetStation().GetLocation(), Player->GetActorLocation()) < 5.);
			TestTrue(TEXT("Advance to Boss turn"), Turn->EndTurn(Turn->GetTurnNumber()));
			bStartedBossTurn = true;
		}
		if (Turn->GetActiveParticipant() == Boss && World->GetTimeSeconds() < Deadline)
		{
			if (Moving->GetPropertyValue_InContainer(Anim) && !bSawMontage)
			{
				bMoved = true;
				bWalkPose |= IdleCalf.AngularDistance(Mesh->GetBoneTransform(Calf, FTransform::Identity).GetRotation()) > .12;
				const FVector Approach = (Player->GetActorLocation() - Station.GetLocation()).GetSafeNormal2D();
				bApproachFacing |= FVector::DotProduct(Boss->GetActorForwardVector(), Approach) > .98;
			}
			if (const auto* Montage = Anim->GetCurrentActiveMontage(); Montage && Montage->GetFName() == TEXT("AM_BossSword")
				&& Anim->GetSlotMontageLocalWeight(TEXT("DefaultSlot")) > .01f)
			{
				bSawMontage = true;
				const FVector Direction = (Player->GetActorLocation() - Boss->GetActorLocation()).GetSafeNormal2D();
				bFacedTarget |= FVector::DotProduct(Boss->GetActorForwardVector(), Direction) >= .99;
			}
			return false;
		}

		if (AnimationSettleTime == 0.)
		{
			AnimationSettleTime = World->GetTimeSeconds() + .2;
		}
		if (World->GetTimeSeconds() < AnimationSettleTime)
		{
			return false;
		}

		TestTrue(TEXT("Approach drives locomotion"), bMoved);
		TestTrue(TEXT("Approach evaluates a moving leg pose"), bWalkPose);
		TestTrue(TEXT("Boss faces its approach direction"), bApproachFacing);
		TestTrue(TEXT("Attack montage plays over locomotion"), bSawMontage);
		TestTrue(TEXT("Boss faces player during attack"), bFacedTarget);
		TestEqual(TEXT("Boss returns the turn to player"), Turn->GetActiveParticipant(), static_cast<AActor*>(Player));
		TestTrue(TEXT("Boss returns to its station"), Boss->GetActorLocation().Equals(Station.GetLocation(), 2.));
		TestFalse(TEXT("Movement animation stops at station"), Moving->GetPropertyValue_InContainer(Anim));
		Turn->Stop();
		return true;
	})));
	return true;
}

#endif
