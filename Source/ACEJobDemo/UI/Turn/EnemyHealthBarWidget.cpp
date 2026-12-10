#include "EnemyHealthBarWidget.h"

#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"

void UEnemyHealthBarWidget::UpdateHealth(float Health, float MaxHealth)
{
	if (HealthBar)
	{
		HealthBar->SetPercent(MaxHealth > 0.f ? FMath::Clamp(Health / MaxHealth, 0.f, 1.f) : 0.f);
	}
	if (HealthText)
	{
		HealthText->SetText(FText::Format(NSLOCTEXT("EnemyHealthBar", "Health", "{0} / {1}"),
			FMath::CeilToInt(Health), FMath::CeilToInt(MaxHealth)));
	}
}
