#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "SystemMapHUD.generated.h"

/** Placeholder canvas HUD for the system map. Will be replaced by UMG widgets. */
UCLASS()
class VOIDFRONTIER_API ASystemMapHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;

protected:
	UPROPERTY(EditDefaultsOnly, Category = "HUD")
	float TextScale = 1.2f;

	UPROPERTY(EditDefaultsOnly, Category = "HUD")
	FLinearColor PanelColor = FLinearColor(0.f, 0.f, 0.f, 0.65f);

private:
	/** Draws lines in a panel. AnchorRight puts the panel's right edge at X. */
	void DrawPanel(float X, float Y, const TArray<FString>& Lines, bool bAnchorRight = false);
};
