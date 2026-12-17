#pragma once

#include "Components/Button.h"
#include "CountyActionButton.generated.h"

UCLASS()
class UCountyActionButton : public UButton
{
	GENERATED_BODY()

public:
	void SetAction(TFunction<void()> InAction)
	{
		Action = MoveTemp(InAction);
		OnClicked.AddUniqueDynamic(this, &UCountyActionButton::RunAction);
	}

private:
	UFUNCTION()
	void RunAction()
	{
		if (Action) Action();
	}

	TFunction<void()> Action;
};
