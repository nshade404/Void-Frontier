#include "Ship/ShipEngine.h"

#define LOCTEXT_NAMESPACE "ShipEngine"

FShipEngineStats UShipEngineLibrary::GetEngineStats(EShipEngineType Engine)
{
	FShipEngineStats Stats;
	switch (Engine)
	{
	case EShipEngineType::HeavyThruster:
		Stats.DisplayName = LOCTEXT("HeavyThruster", "Heavy Thruster");
		Stats.JumpRange = 1;
		Stats.FuelPerJump = 1;
		Stats.DodgeBonus = 0.15f;
		break;
	case EShipEngineType::StandardDrive:
		Stats.DisplayName = LOCTEXT("StandardDrive", "Standard Drive");
		Stats.JumpRange = 2;
		Stats.FuelPerJump = 2;
		Stats.DodgeBonus = 0.05f;
		break;
	case EShipEngineType::JumpDrive:
		Stats.DisplayName = LOCTEXT("JumpDrive", "Jump Drive");
		Stats.JumpRange = 3;
		Stats.FuelPerJump = 3;
		Stats.DodgeBonus = 0.f;
		break;
	}
	return Stats;
}

#undef LOCTEXT_NAMESPACE
