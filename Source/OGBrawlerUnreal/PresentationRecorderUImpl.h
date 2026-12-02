#pragma once
// SPDX-License-Identifier: BUSL-1.1
// docs/PresentationRecorderUImpl-rationale.md

#include "CoreMinimal.h"

#define OG_PRESENTATION_RECORDER (!UE_BUILD_SHIPPING)

#if OG_PRESENTATION_RECORDER

#include "OGBrawlerUnreal/PresentationRecordUImpl.h"

#include <string>

class UWorld;
struct FTickFunction;

namespace presentationRecorderUImpl
{

bool active();

presentationRecord::Placement place(const UWorld* world, std::uint32_t tickGroup);

std::uint32_t tickGroupOf(const FTickFunction& tickFunction);

void writeLine(const std::string& line);

template <typename RecordT>
void write(const RecordT& record)
{
	writeLine(presentationRecord::encode(record));
}

std::string utf8Of(const FString& text);

void tickInputScript(UWorld* world);

} // namespace presentationRecorderUImpl

#endif
