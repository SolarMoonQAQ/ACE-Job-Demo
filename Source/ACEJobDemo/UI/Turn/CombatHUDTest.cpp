#if WITH_DEV_AUTOMATION_TESTS

#include "TurnHUDWidget.h"
#include "EnemyHealthBarComponent.h"
#include "SkillSlotWidget.h"
#include "../../Combat/Boss/BossTurnComponent.h"
#include "../../Combat/CombatAttributeSet.h"
#include "../../Encounter/EncounterLibrary.h"
#include "../../Turn/TurnComponent.h"
#include "AbilitySystemComponent.h"
#include "Components/Image.h"
#include "Components/PanelWidget.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Misc/AutomationTest.h"
#include "UObject/UObjectIterator.h"
#include "UnrealClient.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCombatHUDTest, "ACEJobDemo.UI.CombatHUD",
	EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

DEFINE_LATENT_AUTOMATION_COMMAND_ONE_PARAMETER(FCheckCombatHUD, TFunction<bool()>, Check);
bool FCheckCombatHUD::Update()
{
	return Check();
}

bool FCombatHUDTest::RunTest(const FString& Parameters)
{
	UWorld* World = GEngine->GameViewport ? GEngine->GameViewport->GetWorld() : nullptr;
	APlayerController* Controller = World ? World->GetFirstPlayerController() : nullptr;
	APawn* Player = Controller ? Controller->GetPawn() : nullptr;
	if (!TestNotNull(TEXT("Standalone player"), Player))
	{
		return false;
	}
	AActor* Boss = nullptr;
	for (AActor* Actor : TActorRange<AActor>(World))
	{
		if (Actor->FindComponentByClass<UBossTurnComponent>())
		{
			Boss = Actor;
			break;
		}
	}
	auto* System = Player->FindComponentByClass<UAbilitySystemComponent>();
	if (!TestNotNull(TEXT("Encounter target"), Boss) || !TestNotNull(TEXT("Player attributes"), System))
	{
		return false;
	}
	auto* EnemyBar = Boss->FindComponentByClass<UEnemyHealthBarComponent>();
	auto* EnemyAttributes = Boss->FindComponentByClass<UAbilitySystemComponent>();
	if (!TestNotNull(TEXT("Boss overhead health component"), EnemyBar)
		|| !TestNotNull(TEXT("Boss attributes"), EnemyAttributes))
	{
		return false;
	}
	TestFalse(TEXT("Enemy health is hidden outside of combat"), EnemyBar->IsVisible());
	auto* Turn = NewObject<UTurnComponent>(Player);
	Turn->RegisterComponent();
	if (!TestTrue(TEXT("Start encounter"), UEncounterLibrary::StartEncounter(Turn, {Player, Boss})))
	{
		return false;
	}
	auto* EnemyWidget = EnemyBar->GetUserWidgetObject();
	if (!TestNotNull(TEXT("Enemy health widget"), EnemyWidget))
	{
		return false;
	}
	auto* EnemyProgress = Cast<UProgressBar>(EnemyWidget->GetWidgetFromName(TEXT("HealthBar")));
	auto* EnemyNumber = Cast<UTextBlock>(EnemyWidget->GetWidgetFromName(TEXT("HealthText")));
	if (!TestNotNull(TEXT("Enemy health bar"), EnemyProgress) || !TestNotNull(TEXT("Enemy health label"), EnemyNumber))
	{
		return false;
	}
	TestTrue(TEXT("Enemy health becomes visible during combat"), EnemyBar->IsVisible());
	EnemyAttributes->SetNumericAttributeBase(UCombatAttributeSet::GetMaxHealthAttribute(), 240.f);
	EnemyAttributes->SetNumericAttributeBase(UCombatAttributeSet::GetHealthAttribute(), 144.f);
	TestEqual(TEXT("Enemy health bar follows GAS"), EnemyProgress->GetPercent(), .6f);
	TestTrue(TEXT("Enemy health shows current and max"), EnemyNumber->GetText().ToString().Contains(TEXT("144 / 240")));

	UTurnHUDWidget* HUD = nullptr;
	for (auto* Candidate : TObjectRange<UTurnHUDWidget>())
	{
		if (Candidate->GetOwningPlayer() == Controller)
		{
			HUD = Candidate;
			break;
		}
	}
	if (!TestNotNull(TEXT("Combat HUD"), HUD))
	{
		return false;
	}

	auto* Health = Cast<UProgressBar>(HUD->GetWidgetFromName(TEXT("HealthBar")));
	auto* AP = Cast<UProgressBar>(HUD->GetWidgetFromName(TEXT("ActionPointsBar")));
	auto* HealthText = Cast<UTextBlock>(HUD->GetWidgetFromName(TEXT("HealthText")));
	auto* APText = Cast<UTextBlock>(HUD->GetWidgetFromName(TEXT("ActionPointsText")));
	auto* TurnStatus = Cast<UTextBlock>(HUD->GetWidgetFromName(TEXT("TurnStatusText")));
	auto* Hint = Cast<UTextBlock>(HUD->GetWidgetFromName(TEXT("TargetHintText")));
	auto* Slots = Cast<UPanelWidget>(HUD->GetWidgetFromName(TEXT("SkillBar")));
	auto* EndTurn = HUD->GetWidgetFromName(TEXT("EndTurnButton"));
	if (!TestNotNull(TEXT("Health bar"), Health) || !TestNotNull(TEXT("AP bar"), AP)
		|| !TestNotNull(TEXT("Health label"), HealthText) || !TestNotNull(TEXT("AP label"), APText)
		|| !TestNotNull(TEXT("Turn status"), TurnStatus) || !TestNotNull(TEXT("Target prompt"), Hint)
		|| !TestNotNull(TEXT("Skill bar"), Slots) || !TestNotNull(TEXT("End turn control"), EndTurn))
	{
		return false;
	}

	TestTrue(TEXT("Player can end their turn"), EndTurn->GetIsEnabled());
	TestTrue(TEXT("Round shown"), TurnStatus->GetText().ToString().Contains(TEXT("1")));
	TestTrue(TEXT("Sword and Fireball slots are present"), Slots->GetChildrenCount() >= 2);
	for (UWidget* Entry : Slots->GetAllChildren())
	{
		if (const auto* Slot = Cast<USkillSlotWidget>(Entry))
		{
			if (Slot->GetShortcut() != EKeys::One && Slot->GetShortcut() != EKeys::Two)
			{
				continue;
			}
			const auto* Icon = Cast<UImage>(Slot->GetWidgetFromName(TEXT("Icon")));
			TestTrue(TEXT("Skill icon is assigned"), Icon && Icon->GetBrush().GetResourceObject());
			const auto* Cost = Cast<UTextBlock>(Slot->GetWidgetFromName(TEXT("CostText")));
			TestTrue(TEXT("Skill AP cost is populated"), Cost && !Cost->GetText().IsEmpty());
		}
	}

	System->SetNumericAttributeBase(UCombatAttributeSet::GetMaxHealthAttribute(), 125.f);
	System->SetNumericAttributeBase(UCombatAttributeSet::GetHealthAttribute(), 75.f);
	System->SetNumericAttributeBase(UCombatAttributeSet::GetMaxActionPointsAttribute(), 4.f);
	System->SetNumericAttributeBase(UCombatAttributeSet::GetActionPointsAttribute(), 1.f);
	TestEqual(TEXT("Health display follows current and max HP"), Health->GetPercent(), .6f);
	TestEqual(TEXT("AP display follows current and max AP"), AP->GetPercent(), .25f);
	TestTrue(TEXT("Numeric HP label follows attributes"), HealthText->GetText().ToString().Contains(TEXT("75 / 125")));
	TestTrue(TEXT("Numeric AP label follows attributes"), APText->GetText().ToString().Contains(TEXT("1 / 4")));

	if (auto* Slot = Cast<USkillSlotWidget>(Slots->GetChildAt(0)))
	{
		Slot->RequestClick();
		TestEqual(TEXT("Target selection shows hint"), Hint->GetVisibility(), ESlateVisibility::HitTestInvisible);
	}

	const double CaptureAfter = FPlatformTime::Seconds() + .35;
	const bool bCapture = FParse::Param(FCommandLine::Get(), TEXT("CaptureCombatHUD"));
	ADD_LATENT_AUTOMATION_COMMAND(FCheckCombatHUD(([=, this, bCaptured = false, FinishAfter = 0.]() mutable
	{
		const double Now = FPlatformTime::Seconds();
		if (Now < CaptureAfter)
		{
			return false;
		}
		if (bCapture && !bCaptured)
		{
			FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("EnemyHealthBar.png")),
				true, false);
			bCaptured = true;
			FinishAfter = Now + 1.;
			return false;
		}
		if (Now < FinishAfter)
		{
			return false;
		}

		Turn->SetTurnEndBlocked(true);
		System->SetNumericAttributeBase(UCombatAttributeSet::GetActionPointsAttribute(), 0.f);
		TestFalse(TEXT("End turn is disabled during skill execution"), EndTurn->GetIsEnabled());
		Turn->SetTurnEndBlocked(false);
		Turn->Stop();
		TestEqual(TEXT("HUD hides outside of combat"), HUD->GetVisibility(), ESlateVisibility::Collapsed);
		TestFalse(TEXT("Enemy health hides after combat"), EnemyBar->IsVisible());
		return true;
	})));
	return true;
}

#endif
