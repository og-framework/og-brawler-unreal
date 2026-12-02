// SPDX-License-Identifier: BUSL-1.1
// docs/PresentationRecorderUImpl-rationale.md

#include "OGBrawlerUnreal/PresentationRecorderUImpl.h"

#if OG_PRESENTATION_RECORDER

#include "Containers/StringConv.h"
#include "Engine/Engine.h"
#include "Engine/EngineBaseTypes.h"
#include "Engine/World.h"
#include "GenericPlatform/GenericPlatformFile.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformFileManager.h"
#include "HAL/PlatformProcess.h"
#include "InputCoreTypes.h"
#include "Misc/App.h"
#include "Misc/Paths.h"

#include <limits>
#include <string>
#include <vector>

DEFINE_LOG_CATEGORY_STATIC(LogOGPresentationRecord, Log, All);

namespace
{

FString g_recordName;
FAutoConsoleVariableRef CVarPresentationRecord(TEXT("og.test.presentationRecord"), g_recordName,
	TEXT("Dev builds only (compiled out of Shipping). The name of a presentation recording: the solo and shared camera's ")
	TEXT("inputs and outputs, the visualization seam's calls and the HUD's draw calls, per frame, with each call's tick group and ")
	TEXT("order, written to Saved/PresentationRecordings/<name>.ogrec. Letters, digits, '_' and '-' only. Empty is off."),
	ECVF_Default);

FString g_inputScript;
FAutoConsoleVariableRef CVarPresentationInputScript(TEXT("og.test.presentationInputScript"), g_inputScript,
	TEXT("Dev builds only (compiled out of Shipping). Timed forced keys for the primary local player, through Enhanced Input's ")
	TEXT("Input.+key / Input.-key: steps such as 4+LeftMouseButton;4.2-LeftMouseButton (seconds after the primary local ")
	TEXT("brawler's first camera tick, then + to press or - to release, then the key name). Read once. Empty is off."),
	ECVF_Default);

struct RecorderState
{
	FString resolvedName;
	bool resolved = false;
	IFileHandle* file = nullptr;
	bool headerWritten = false;
	std::uint64_t frame = std::numeric_limits<std::uint64_t>::max();
	std::uint32_t seq = 0u;
	std::string pending;
};

RecorderState g_recorder;

struct InputScriptStep
{
	double seconds = 0.0;
	bool press = false;
	FString key;
};

struct InputScriptState
{
	bool read = false;
	bool refused = false;
	std::vector<InputScriptStep> steps;
	std::size_t next = 0u;
	double startSeconds = 0.0;
};

InputScriptState g_inputScriptState;

bool validRecordName(const FString& name)
{
	if (name.IsEmpty() || name.Len() > 64)
		return false;
	for (const TCHAR c : name)
	{
		if (!FChar::IsAlnum(c) && c != TEXT('_') && c != TEXT('-'))
			return false;
	}
	return true;
}

void openRecording()
{
	g_recorder.resolved = true;
	g_recorder.resolvedName = g_recordName;
	if (!validRecordName(g_recordName))
	{
		UE_LOG(LogOGPresentationRecord, Error,
			TEXT("[PresentationRecord.Refused] name \"%s\": letters, digits, '_' and '-' only, 1 to 64 characters; nothing is recorded"),
			*g_recordName);
		return;
	}
	IPlatformFile& platformFile = FPlatformFileManager::Get().GetPlatformFile();
	const FString directory = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("PresentationRecordings"));
	platformFile.CreateDirectoryTree(*directory);
	const FString path = directory / (g_recordName + TEXT(".ogrec"));
	g_recorder.file = platformFile.OpenWrite(*path);
	if (g_recorder.file == nullptr)
	{
		UE_LOG(LogOGPresentationRecord, Error, TEXT("[PresentationRecord.Refused] cannot open %s; nothing is recorded"), *path);
		return;
	}
	UE_LOG(LogOGPresentationRecord, Log, TEXT("[PresentationRecord.Open] path=%s pid=%u"), *path, FPlatformProcess::GetCurrentProcessId());
}

void writeRaw(const std::string& line)
{
	g_recorder.pending.append(line);
	g_recorder.pending.push_back('\n');
}

void flushPending()
{
	if (!g_recorder.pending.empty())
	{
		g_recorder.file->Write(reinterpret_cast<const uint8*>(g_recorder.pending.data()), static_cast<int64>(g_recorder.pending.size()));
		g_recorder.pending.clear();
	}
	g_recorder.file->Flush();
}

bool parseInputScript(const FString& text, std::vector<InputScriptStep>& steps, FString& badToken)
{
	TArray<FString> tokens;
	text.ParseIntoArray(tokens, TEXT(";"), true);
	double lastSeconds = 0.0;
	for (const FString& token : tokens)
	{
		badToken = token;
		int32 sign = INDEX_NONE;
		for (int32 index = 1; index < token.Len(); ++index)
		{
			if (token[index] == TEXT('+') || token[index] == TEXT('-'))
			{
				sign = index;
				break;
			}
		}
		if (sign == INDEX_NONE)
			return false;
		const FString secondsText = token.Left(sign);
		const FString key = token.Mid(sign + 1);
		if (!secondsText.IsNumeric() || secondsText.StartsWith(TEXT("-")) || key.IsEmpty())
			return false;
		if (!FKey(FName(*key)).IsValid())
			return false;
		const double seconds = FCString::Atod(*secondsText);
		if (seconds < lastSeconds)
			return false;
		lastSeconds = seconds;
		steps.push_back(InputScriptStep{ seconds, token[sign] == TEXT('+'), key });
	}
	badToken.Reset();
	return !steps.empty();
}

} // namespace

namespace presentationRecorderUImpl
{

bool active()
{
	if (g_recordName.IsEmpty())
		return false;
	if (!g_recorder.resolved || g_recorder.resolvedName != g_recordName)
	{
		if (g_recorder.file != nullptr)
		{
			flushPending();
			delete g_recorder.file;
			g_recorder = RecorderState{};
		}
		openRecording();
	}
	return g_recorder.file != nullptr;
}

presentationRecord::Placement place(const UWorld* world, std::uint32_t tickGroup)
{
	check(IsInGameThread());
	check(g_recorder.file != nullptr);
	if (!g_recorder.headerWritten)
	{
		g_recorder.headerWritten = true;
		presentationRecord::Header header;
		header.netMode = (world != nullptr) ? static_cast<std::uint32_t>(world->GetNetMode()) : 0u;
		header.map = (world != nullptr) ? utf8Of(world->GetMapName()) : std::string();
		writeRaw(presentationRecord::encode(header));
	}
	const std::uint64_t frame = GFrameCounter;
	if (frame != g_recorder.frame)
	{
		flushPending();
		g_recorder.frame = frame;
		g_recorder.seq = 0u;
		presentationRecord::FrameStart start;
		start.frame = frame;
		start.worldDeltaSeconds = (world != nullptr) ? world->GetDeltaSeconds() : 0.f;
		start.appDeltaSeconds = FApp::GetDeltaTime();
		writeRaw(presentationRecord::encode(start));
	}
	return presentationRecord::Placement{ frame, g_recorder.seq++, tickGroup };
}

std::uint32_t tickGroupOf(const FTickFunction& tickFunction)
{
	return static_cast<std::uint32_t>(tickFunction.GetActualTickGroup());
}

void writeLine(const std::string& line)
{
	check(IsInGameThread());
	check(g_recorder.file != nullptr);
	writeRaw(line);
}

std::string utf8Of(const FString& text)
{
	const FTCHARToUTF8 converted(*text);
	return std::string(converted.Get(), static_cast<std::size_t>(converted.Length()));
}

void tickInputScript(UWorld* world)
{
	if (g_inputScript.IsEmpty() || world == nullptr || GEngine == nullptr)
		return;
	InputScriptState& script = g_inputScriptState;
	if (!script.read)
	{
		script.read = true;
		FString badToken;
		if (!parseInputScript(g_inputScript, script.steps, badToken))
		{
			script.refused = true;
			UE_LOG(LogOGPresentationRecord, Error,
				TEXT("[PresentationRecord.InputScript] refused: bad token \"%s\" in \"%s\"; no step runs"), *badToken, *g_inputScript);
			return;
		}
		script.startSeconds = world->GetTimeSeconds();
		UE_LOG(LogOGPresentationRecord, Log, TEXT("[PresentationRecord.InputScript] armed: steps=%d script \"%s\""),
			static_cast<int32>(script.steps.size()), *g_inputScript);
	}
	if (script.refused)
		return;
	const double elapsed = world->GetTimeSeconds() - script.startSeconds;
	while (script.next < script.steps.size() && script.steps[script.next].seconds <= elapsed)
	{
		const InputScriptStep& step = script.steps[script.next++];
		const FString command = FString::Printf(TEXT("Input.%skey %s"), step.press ? TEXT("+") : TEXT("-"), *step.key);
		GEngine->Exec(world, *command);
		UE_LOG(LogOGPresentationRecord, Log, TEXT("[PresentationRecord.InputScript] step %d at %.3f s: %s frame=%llu"),
			static_cast<int32>(script.next), elapsed, *command, static_cast<unsigned long long>(GFrameCounter));
	}
}

} // namespace presentationRecorderUImpl

#endif
