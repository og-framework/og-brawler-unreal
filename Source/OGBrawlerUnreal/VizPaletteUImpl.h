#pragma once
// SPDX-License-Identifier: BUSL-1.1
// docs/VizPaletteUImpl-rationale.md

#include "CoreMinimal.h"
#include "OGBrawler/Presentation/VizPalette.h"
#include "OGBrawler/SimCharacterId.h"

namespace vizPaletteUImpl
{
	inline FColor toFColor(const vizPalette::Srgb8Color& color)
	{
		return FColor(color.r, color.g, color.b, color.a);
	}

	inline FLinearColor toFLinearColor(const vizPalette::LinearColor& color)
	{
		return FLinearColor(color.r, color.g, color.b, color.a);
	}

	inline FColor vizColor(unsigned int colorId)
	{
		return toFColor(vizPalette::vizColor(colorId));
	}

	inline FLinearColor brawlerColor(SimCharacterId id)
	{
		if (id == SimCharacterId::None)
			return FLinearColor::White;
		checkf(id != SimCharacterId::None,
			TEXT("brawlerColor: vizPalette::tintIndexFor has no entry for SimCharacterId::None (0 - 1 wraps to a real ")
			TEXT("palette entry), so a character without an id must take the White branch above, never this call."));
		return toFLinearColor(vizPalette::kBrawlerPalette[vizPalette::tintIndexFor(id)]);
	}
}
