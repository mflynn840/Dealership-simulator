// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"

namespace county::sim
{
	struct BusinessSnapshot;
	struct CountyDomainsSnapshot;
}

namespace CountyBusinessCheckpoint
{
	bool Capture(county::sim::BusinessSnapshot Businesses, county::sim::CountyDomainsSnapshot Domains, TArray<uint8>& OutBytes);
	bool Restore(const TArray<uint8>& Bytes, county::sim::BusinessSnapshot& OutBusinesses, county::sim::CountyDomainsSnapshot& OutDomains);
}
