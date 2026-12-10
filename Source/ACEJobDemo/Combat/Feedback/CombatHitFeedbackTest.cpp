#if WITH_DEV_AUTOMATION_TESTS

#include "../Boss/BossTurnComponent.h"
#include "CombatHitCameraShake.h"
#include "CombatHitFeedback.h"
#include "Camera/CameraModifier_CameraShake.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/Engine.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCombatHitCameraShakeTest, "ACEJobDemo.Combat.HitCameraShake",
	EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

namespace
{
	UWorld* FindGameWorld()
	{
		for (const FWorldContext& Context : GEngine->GetWorldContexts())
		{
			if (Context.WorldType == EWorldType::Game)
			{
				return Context.World();
			}
		}
		return nullptr;
	}

	int32 CountHitShakes(APlayerController& Player, TArray<FActiveCameraShakeInfo>& OutShakes)
	{
		OutShakes.Reset();
		if (auto* Modifier = Player.PlayerCameraManager ? Cast<UCameraModifier_CameraShake>(
			Player.PlayerCameraManager->FindCameraModifierByClass(UCameraModifier_CameraShake::StaticClass())) : nullptr)
		{
			Modifier->GetActiveCameraShakes(OutShakes);
		}

		int32 Count = 0;
		for (const FActiveCameraShakeInfo& Shake : OutShakes)
		{
			Count += Shake.ShakeInstance && Shake.ShakeInstance->IsA<UCombatHitCameraShake>() ? 1 : 0;
		}
		return Count;
	}
}

bool FCombatHitCameraShakeTest::RunTest(const FString& Parameters)
{
	UWorld* World = FindGameWorld();
	if (!TestNotNull(TEXT("Standalone TurnDemo world"), World))
	{
		return false;
	}

	APlayerController* Player = World->GetFirstPlayerController();
	APawn* Pawn = Player ? Player->GetPawn() : nullptr;
	APlayerCameraManager* CameraManager = Player ? Player->PlayerCameraManager.Get() : nullptr;
	if (!TestNotNull(TEXT("Local player"), Pawn) || !TestNotNull(TEXT("Player camera manager"), CameraManager))
	{
		return false;
	}

	AActor* Remote = nullptr;
	for (AActor* Actor : TActorRange<AActor>(World))
	{
		if (Actor != Pawn && Actor->FindComponentByClass<UBossTurnComponent>())
		{
			Remote = Actor;
			break;
		}
	}
	if (!TestNotNull(TEXT("Participant without a local controller"), Remote))
	{
		return false;
	}

	const auto* ShakeDefaults = UCombatHitCameraShake::StaticClass()->GetDefaultObject<UCombatHitCameraShake>();
	TestTrue(TEXT("Hit shake uses the hit shake pattern"),
		ShakeDefaults && ShakeDefaults->GetRootShakePattern()
		&& ShakeDefaults->GetRootShakePattern()->IsA<UCombatHitShakePattern>());
	TestTrue(TEXT("Hit shake has a positive fixed duration"),
		ShakeDefaults && ShakeDefaults->GetCameraShakeDuration().IsFixed()
		&& ShakeDefaults->GetCameraShakeDuration().Get() > 0.f);

	CameraManager->StopAllCameraShakes(true);
	TArray<FActiveCameraShakeInfo> Shakes;
	TestEqual(TEXT("No shake before a hit"), CountHitShakes(*Player, Shakes), 0);

	UCombatHitFeedback::PlayHitCameraShake(Pawn, Remote);
	TestEqual(TEXT("Local attacker gets a shake"), CountHitShakes(*Player, Shakes), 1);

	UCombatHitFeedback::PlayHitCameraShake(Remote, Pawn);
	TestEqual(TEXT("Local victim gets a shake"), CountHitShakes(*Player, Shakes), 1);

	UCombatHitFeedback::PlayHitCameraShake(Remote, nullptr);
	TestEqual(TEXT("Remote participants never shake the local camera"), CountHitShakes(*Player, Shakes), 1);

	CameraManager->StopAllCameraShakes(true);
	TestEqual(TEXT("StopAllCameraShakes clears the hit shake"), CountHitShakes(*Player, Shakes), 0);
	return true;
}

#endif
