#include "TurnHUDWidget.h"

#include "../../Combat/CombatActionComponent.h"
#include "../../Combat/CombatAttributeSet.h"
#include "../../Combat/CombatSkillAbility.h"
#include "../../Combat/Defense/CombatParryComponent.h"
#include "../../Selection/ActorTargetSelector.h"
#include "../../Turn/TurnComponent.h"
#include "AbilitySystemComponent.h"
#include "Components/PanelWidget.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "EndTurnWidget.h"
#include "SkillSlotWidget.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Input/Events.h"
#include "Input/Reply.h"

namespace
{
	const TArray<FGameplayAttribute>& GetDisplayedCombatAttributes()
	{
		static const TArray<FGameplayAttribute> Attributes = {
			UCombatAttributeSet::GetHealthAttribute(), UCombatAttributeSet::GetMaxHealthAttribute(),
			UCombatAttributeSet::GetActionPointsAttribute(), UCombatAttributeSet::GetMaxActionPointsAttribute()
		};
		return Attributes;
	}

	float GetResourceFraction(float Value, float MaxValue)
	{
		return MaxValue > 0.f ? FMath::Clamp(Value / MaxValue, 0.f, 1.f) : 0.f;
	}
}

void UTurnHUDWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	SetIsFocusable(true);
}

void UTurnHUDWidget::NativeConstruct()
{
	Super::NativeConstruct();
	Selector = NewObject<UActorTargetSelector>(this);
	SetTurnComponent(Turn.Get());
}

void UTurnHUDWidget::NativeDestruct()
{
	if (Selector)
	{
		Selector->Cancel();
	}
	PreviewTarget.Reset();
	RemoveTurnBindings();
	BindCombatActions(nullptr);
	UpdateEncounterCursor(false);
	Super::NativeDestruct();
}

void UTurnHUDWidget::SetTurnComponent(UTurnComponent* InTurn)
{
	if (Turn.Get() != InTurn && Selector)
	{
		Selector->Cancel();
	}
	RemoveTurnBindings();
	Turn = InTurn;
	if (UTurnComponent* CurrentTurn = Turn.Get())
	{
		CurrentTurn->OnTurnChanged.AddUniqueDynamic(this, &UTurnHUDWidget::RefreshTurnHUD);
		if (AActor* Owner = CurrentTurn->GetOwner())
		{
			Owner->OnEndPlay.AddUniqueDynamic(this, &UTurnHUDWidget::OnTurnOwnerEndPlay);
		}
	}
	RefreshTurnHUD();
}

void UTurnHUDWidget::RemoveTurnBindings()
{
	if (UTurnComponent* CurrentTurn = Turn.Get())
	{
		CurrentTurn->OnTurnChanged.RemoveDynamic(this, &UTurnHUDWidget::RefreshTurnHUD);
		if (AActor* Owner = CurrentTurn->GetOwner())
		{
			Owner->OnEndPlay.RemoveDynamic(this, &UTurnHUDWidget::OnTurnOwnerEndPlay);
		}
	}
}

void UTurnHUDWidget::OnTurnOwnerEndPlay(AActor* Actor, EEndPlayReason::Type EndPlayReason)
{
	SetTurnComponent(nullptr);
}

void UTurnHUDWidget::RefreshTurnHUD()
{
	UTurnComponent* ActiveTurn = Turn.Get();
	if (ActiveTurn && !ActiveTurn->IsRunning())
	{
		ActiveTurn = nullptr;
	}

	const APawn* PlayerPawn = GetOwningPlayerPawn();
	auto* NewActions = ActiveTurn && PlayerPawn ? PlayerPawn->FindComponentByClass<UCombatActionComponent>() : nullptr;
	BindCombatActions(NewActions);
	UpdateEncounterCursor(AbilitySystem.IsValid());
	RefreshSkillBar();
	RefreshCombatControls();
	if (NewActions && ActiveTurn->GetActiveParticipant() == PlayerPawn)
	{
		SetUserFocus(GetOwningPlayer());
	}
	OnTurnChanged(ActiveTurn);
}

void UTurnHUDWidget::BindCombatActions(UCombatActionComponent* InActions)
{
	if (CombatActions == InActions)
	{
		return;
	}
	if (Selector)
	{
		Selector->Cancel();
	}
	if (UAbilitySystemComponent* Previous = AbilitySystem.Get())
	{
		for (const auto& Attribute : GetDisplayedCombatAttributes())
		{
			Previous->GetGameplayAttributeValueChangeDelegate(Attribute).RemoveAll(this);
		}
		Previous->OnAbilityEnded.RemoveAll(this);
	}
	CombatActions.Reset();
	AbilitySystem.Reset();
	RefreshSkillBar();
	CombatActions = InActions;
	AbilitySystem = InActions ? InActions->GetAbilitySystem() : nullptr;
	if (UAbilitySystemComponent* NewAbilitySystem = AbilitySystem.Get())
	{
		for (const auto& Attribute : GetDisplayedCombatAttributes())
		{
			NewAbilitySystem->GetGameplayAttributeValueChangeDelegate(Attribute).AddUObject(this, &UTurnHUDWidget::OnCombatAttributeChanged);
		}
		NewAbilitySystem->OnAbilityEnded.AddUObject(this, &UTurnHUDWidget::OnCombatAbilityEnded);
	}
}

void UTurnHUDWidget::RefreshCombatControls()
{
	const UAbilitySystemComponent* Attributes = AbilitySystem.Get();
	const UTurnComponent* CurrentTurn = Turn.Get();
	const bool bSelecting = Selector && Selector->IsSelecting();
	const bool bInCombat = CurrentTurn && CurrentTurn->IsRunning();
	SetVisibility(bInCombat
		? (bSelecting ? ESlateVisibility::Visible : ESlateVisibility::SelfHitTestInvisible)
		: ESlateVisibility::Collapsed);

	if (EndTurnButton)
	{
		EndTurnButton->UpdateTurnVisibility(bInCombat ? Turn.Get() : nullptr);
	}
	bWasTurnEndBlocked = bInCombat && CurrentTurn->IsTurnEndBlocked();

	if (Attributes)
	{
		const float Health = Attributes->GetNumericAttribute(UCombatAttributeSet::GetHealthAttribute());
		const float MaxHealth = Attributes->GetNumericAttribute(UCombatAttributeSet::GetMaxHealthAttribute());
		const float ActionPoints = Attributes->GetNumericAttribute(UCombatAttributeSet::GetActionPointsAttribute());
		const float MaxActionPoints = Attributes->GetNumericAttribute(UCombatAttributeSet::GetMaxActionPointsAttribute());
		if (HealthText)
		{
			HealthText->SetText(FText::Format(NSLOCTEXT("TurnHUD", "HealthValue", "生命值  {0} / {1}"),
				FMath::CeilToInt(Health), FMath::CeilToInt(MaxHealth)));
		}
		if (ActionPointsText)
		{
			ActionPointsText->SetText(FText::Format(NSLOCTEXT("TurnHUD", "APValue", "行动点  {0} / {1}"),
				FMath::FloorToInt(ActionPoints), FMath::FloorToInt(MaxActionPoints)));
		}
		if (HealthBar)
		{
			HealthBar->SetPercent(GetResourceFraction(Health, MaxHealth));
		}
		if (ActionPointsBar)
		{
			ActionPointsBar->SetPercent(GetResourceFraction(ActionPoints, MaxActionPoints));
		}
	}

	if (TurnStatusText && bInCombat)
	{
		const bool bPlayerTurn = CurrentTurn->GetActiveParticipant() == GetOwningPlayerPawn();
		const FText Status = bPlayerTurn
			? (bWasTurnEndBlocked ? NSLOCTEXT("TurnHUD", "ExecutingSkill", "技能执行中") : NSLOCTEXT("TurnHUD", "PlayerTurn", "你的回合"))
			: NSLOCTEXT("TurnHUD", "OtherTurn", "敌方回合");
		TurnStatusText->SetText(FText::Format(NSLOCTEXT("TurnHUD", "CurrentRound", "第 {0} 轮  ·  {1}"),
			CurrentTurn->GetRound(), Status));
	}

	if (TargetHintText)
	{
		const AActor* Target = PreviewTarget.Get();
		const FText Hint = Target
			? FText::Format(NSLOCTEXT("TurnHUD", "ConfirmTarget", "目标：{0}  ·  左键确认  /  右键取消"),
				FText::FromString(Target->GetActorNameOrLabel()))
			: NSLOCTEXT("TurnHUD", "SelectTargetCN", "选择技能目标  ·  右键取消");
		TargetHintText->SetText(bSelecting ? Hint : FText::GetEmpty());
		TargetHintText->SetVisibility(bSelecting ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden);
	}
}

void UTurnHUDWidget::UpdateEncounterCursor(bool bShow)
{
	if (APlayerController* Player = GetOwningPlayer())
	{
		if (bShow && !Player->bShowMouseCursor)
		{
			FInputModeGameAndUI InputMode;
			InputMode.SetHideCursorDuringCapture(false);
			Player->SetInputMode(InputMode);
			Player->SetShowMouseCursor(true);
			bShowingEncounterCursor = true;
		}
		else if (!bShow && bShowingEncounterCursor)
		{
			Player->SetInputMode(FInputModeGameOnly());
			Player->SetShowMouseCursor(false);
			bShowingEncounterCursor = false;
		}
	}
}

void UTurnHUDWidget::OnCombatAttributeChanged(const FOnAttributeChangeData& Change)
{
	RefreshCombatControls();
}

void UTurnHUDWidget::OnCombatAbilityEnded(const FAbilityEndedData& Ended)
{
	RefreshCombatControls();
}

void UTurnHUDWidget::OnSkillClicked(FGameplayAbilitySpecHandle Handle)
{
	if (auto* Actions = CombatActions.Get())
	{
		Actions->RequestSkill(Handle, GetOwningPlayer(), Selector);
		PreviewTarget.Reset();
		RefreshCombatControls();
	}
}

void UTurnHUDWidget::NativeTick(const FGeometry& Geometry, float DeltaTime)
{
	Super::NativeTick(Geometry, DeltaTime);
	if (AbilitySystem.IsValid())
	{
		RefreshSkillBar();
	}
	AActor* CurrentPreview = Selector ? Selector->UpdatePreview() : nullptr;
	const bool bSelecting = Selector && Selector->IsSelecting();
	const bool bTurnEndBlocked = Turn.IsValid() && Turn->IsRunning() && Turn->IsTurnEndBlocked();
	if (PreviewTarget != CurrentPreview || bSelecting != bWasSelecting || bTurnEndBlocked != bWasTurnEndBlocked)
	{
		PreviewTarget = CurrentPreview;
		bWasSelecting = bSelecting;
		RefreshCombatControls();
	}
}

void UTurnHUDWidget::RefreshSkillBar()
{
	const auto* Skills = AbilitySystem.Get();
	const auto* Actions = CombatActions.Get();
	if (!SkillBar || !SkillSlotClass)
	{
		return;
	}

	for (auto It = SkillSlots.CreateIterator(); It; ++It)
	{
		if (!Skills || !Skills->FindAbilitySpecFromHandle(It.Key()))
		{
			It.Value()->RemoveFromParent();
			It.RemoveCurrent();
		}
	}

	if (!Skills || !Actions)
	{
		return;
	}
	for (const FGameplayAbilitySpec& Spec : Skills->GetActivatableAbilities())
	{
		const auto* Skill = Cast<UCombatSkillAbility>(Spec.Ability);
		if (!Skill)
		{
			continue;
		}
		USkillSlotWidget* SkillWidget = SkillSlots.FindRef(Spec.Handle);
		if (!SkillWidget)
		{
			SkillWidget = CreateWidget<USkillSlotWidget>(GetOwningPlayer(), SkillSlotClass);
			if (!SkillWidget)
			{
				continue;
			}
			SkillWidget->OnSkillClicked.AddUniqueDynamic(this, &UTurnHUDWidget::OnSkillClicked);
			SkillBar->AddChild(SkillWidget);
			SkillSlots.Add(Spec.Handle, SkillWidget);
		}
		SkillWidget->SetSkill(Spec.Handle, *Skill, Spec.Level);
		SkillWidget->SetAvailable(Actions->CanRequestSkill(Spec.Handle));
	}
}

FReply UTurnHUDWidget::NativeOnPreviewMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event)
{
	if (Event.GetEffectingButton() == EKeys::LeftMouseButton)
	{
		if (const APawn* Pawn = GetOwningPlayerPawn())
		{
			if (auto* Parry = Pawn->FindComponentByClass<UCombatParryComponent>(); Parry && Parry->TryParry())
			{
				return FReply::Handled();
			}
		}
	}
	return Super::NativeOnPreviewMouseButtonDown(Geometry, Event);
}

FReply UTurnHUDWidget::NativeOnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event)
{
	if (Selector && Selector->IsSelecting())
	{
		const FKey Button = Event.GetEffectingButton();
		if (Button == EKeys::LeftMouseButton || Button == EKeys::RightMouseButton)
		{
			if (Button == EKeys::LeftMouseButton)
			{
				Selector->ConfirmUnderCursor();
			}
			else
			{
				Selector->Cancel();
			}
			PreviewTarget = Selector->UpdatePreview();
			RefreshCombatControls();
			return FReply::Handled();
		}
	}
	return Super::NativeOnMouseButtonDown(Geometry, Event);
}

FReply UTurnHUDWidget::NativeOnPreviewKeyDown(const FGeometry& Geometry, const FKeyEvent& Event)
{
	if (!Event.IsRepeat())
	{
		if (Event.GetKey() == EKeys::Escape && Selector && Selector->IsSelecting())
		{
			Selector->Cancel();
			RefreshCombatControls();
			return FReply::Handled();
		}
		if (SkillBar)
		{
			for (UWidget* Child : SkillBar->GetAllChildren())
			{
				if (auto* SkillWidget = Cast<USkillSlotWidget>(Child); SkillWidget && SkillWidget->GetShortcut() == Event.GetKey())
				{
					SkillWidget->RequestClick();
					return FReply::Handled();
				}
			}
		}
	}
	return Super::NativeOnPreviewKeyDown(Geometry, Event);
}

