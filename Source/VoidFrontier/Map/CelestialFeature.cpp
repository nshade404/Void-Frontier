#include "Map/CelestialFeature.h"

#define LOCTEXT_NAMESPACE "CelestialFeature"

namespace CelestialFeaturePrivate
{
	FCelestialFeatureInfo Make(const FText& Name, const FText& Missions, const FLinearColor& Color, float Weight)
	{
		FCelestialFeatureInfo Info;
		Info.DisplayName = Name;
		Info.MissionSummary = Missions;
		Info.Color = Color;
		Info.GenerationWeight = Weight;
		return Info;
	}
}

FCelestialFeatureInfo UCelestialFeatureLibrary::GetDefaultFeatureInfo(ECelestialFeature Feature)
{
	using namespace CelestialFeaturePrivate;
	switch (Feature)
	{
	case ECelestialFeature::AsteroidBelt:
		return Make(LOCTEXT("AsteroidBelt", "Asteroid Belt"), LOCTEXT("AsteroidBeltMissions", "Mining, salvage sweeps, smuggler hunts"), FLinearColor(0.45f, 0.35f, 0.25f), 3.f);
	case ECelestialFeature::GasGiant:
		return Make(LOCTEXT("GasGiant", "Gas Giant"), LOCTEXT("GasGiantMissions", "Gas harvesting (scoop required), fuel runs"), FLinearColor(0.85f, 0.5f, 0.15f), 2.f);
	case ECelestialFeature::RockyPlanet:
		return Make(LOCTEXT("RockyPlanet", "Rocky Planet / Moon"), LOCTEXT("RockyPlanetMissions", "Surface survey, colony supply, rescue"), FLinearColor(0.35f, 0.45f, 0.3f), 2.f);
	case ECelestialFeature::IceField:
		return Make(LOCTEXT("IceField", "Ice Field"), LOCTEXT("IceFieldMissions", "Water/ice hauling, wreck recovery"), FLinearColor(0.55f, 0.8f, 1.f), 1.5f);
	case ECelestialFeature::Nebula:
		return Make(LOCTEXT("Nebula", "Nebula"), LOCTEXT("NebulaMissions", "Data scans, ambush escort, smuggling"), FLinearColor(0.55f, 0.2f, 0.75f), 1.5f);
	case ECelestialFeature::Derelict:
		return Make(LOCTEXT("Derelict", "Derelict / Station Ruins"), LOCTEXT("DerelictMissions", "Boarding salvage, data recovery"), FLinearColor(0.5f, 0.08f, 0.08f), 1.f);
	case ECelestialFeature::TradeStation:
		return Make(LOCTEXT("TradeStation", "Trade Station"), LOCTEXT("TradeStationMissions", "Trade, repairs, refuel, recruit crew, contracts"), FLinearColor(0.15f, 0.8f, 0.4f), 0.75f);
	case ECelestialFeature::StarCorona:
		return Make(LOCTEXT("StarCorona", "Star Corona / Binary Star"), LOCTEXT("StarCoronaMissions", "Solar collection, research"), FLinearColor(1.f, 0.85f, 0.25f), 0.5f);
	default:
		return FCelestialFeatureInfo();
	}
}

TMap<ECelestialFeature, FCelestialFeatureInfo> UCelestialFeatureLibrary::MakeDefaultFeatureTable()
{
	TMap<ECelestialFeature, FCelestialFeatureInfo> Table;
	for (ECelestialFeature Feature : TEnumRange<ECelestialFeature>())
	{
		Table.Add(Feature, GetDefaultFeatureInfo(Feature));
	}
	return Table;
}

#undef LOCTEXT_NAMESPACE
