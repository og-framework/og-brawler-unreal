#pragma once
// SPDX-License-Identifier: BUSL-1.1
// docs/PresentationRecordUImpl-rationale.md

#include "OGBrawler/BrawlerControlsHud.h"
#include "OGBrawler/BrawlerJoinScreen.h"
#include "OGBrawler/BrawlerScoreboardVisualization.h"
#include "OGBrawler/DAttackCamera.h"
#include "OGBrawler/Presentation/VizDrawList.h"

#include "glm/vec2.hpp"
#include "glm/vec3.hpp"

#include <bit>
#include <charconv>
#include <cstdint>
#include <cstdio>
#include <optional>
#include <string>
#include <string_view>
#include <type_traits>
#include <variant>
#include <vector>

namespace presentationRecord
{

inline constexpr std::uint32_t kFormatVersion = 1u;
inline constexpr std::uint32_t kNotTicked = 255u;

enum class Seam : std::uint8_t
{
	Camera = 0u,
	Visualization = 1u,
	Hud = 2u,
};

struct Placement
{
	std::uint64_t frame = 0u;
	std::uint32_t seq = 0u;
	std::uint32_t tickGroup = kNotTicked;
};

template <typename IO>
void fields(IO& io, Placement& v)
{
	io(v.frame); io(v.seq); io(v.tickGroup);
}

static_assert(sizeof(dAttackCameraBehaviour::OrbitCameraSettings) == 108u,
	"presentationRecord: OrbitCameraSettings changed size; give its new field a place in fields() below, or the recorder "
	"drops it and a replay passes with the field off");

template <typename IO>
void fields(IO& io, dAttackCameraBehaviour::OrbitCameraSettings& v)
{
	io(v.mouseDegreesPerUnit); io(v.stickDeadzone); io(v.stickExponent); io(v.stickYawDegPerSec);
	io(v.stickPitchDegPerSec); io(v.pitchMinDeg); io(v.pitchMaxDeg); io(v.pullYawDegreesPerEFold);
	io(v.pullMaxDegPerSec); io(v.dominanceRatio); io(v.verticalIntentDegPerSec); io(v.verticalHoldoffSeconds);
	io(v.invertMouseY); io(v.invertStickY); io(v.mouseSens); io(v.stickSens); io(v.boomLengthAtTargetPitch);
	io(v.boomLengthAtHorizon); io(v.fovDeg); io(v.fovAxis); io(v.fovDegAtHorizon); io(v.returnDegPerSec);
	io(v.slopePitchMinDeg); io(v.slopePitchMaxDeg); io(v.slopeYawDegPerSec); io(v.slopeYawDwellSeconds);
	io(v.slopeYawEaseSeconds); io(v.slopeYawAccelDegPerSec2);
}

static_assert(sizeof(dAttackCameraBehaviour::OrbitCameraInput) == 56u,
	"presentationRecord: OrbitCameraInput changed size; give its new field a place in fields() below");

template <typename IO>
void fields(IO& io, dAttackCameraBehaviour::OrbitCameraInput& v)
{
	io(v.lookHeld); io(v.mouseUnits); io(v.stick); io(v.targetPitchDeg); io(v.targetUp); io(v.groundUp);
	io(v.groundSupported); io(v.isoYawDeg);
}

static_assert(sizeof(dAttackCameraBehaviour::OrbitCameraState) == 36u,
	"presentationRecord: OrbitCameraState changed size; give its new field a place in fields() below");

template <typename IO>
void fields(IO& io, dAttackCameraBehaviour::OrbitCameraState& v)
{
	io(v.yawDeg); io(v.pitchDeg); io(v.holdoffSeconds); io(v.frameUp); io(v.slopeDwellSeconds);
	io(v.slopeDwellYawDeg); io(v.slopeYawRateDegPerSec);
}

static_assert(sizeof(dAttackCameraBehaviour::IsoFramingSettings) == 24u,
	"presentationRecord: IsoFramingSettings changed size; give its new field a place in fields() below");

template <typename IO>
void fields(IO& io, dAttackCameraBehaviour::IsoFramingSettings& v)
{
	io(v.fovDeg); io(v.fovAxis); io(v.marginH); io(v.marginV); io(v.minDist); io(v.maxDist);
}

static_assert(sizeof(brawlerControlsHud::ControlsHudInput) == 8u,
	"presentationRecord: ControlsHudInput changed size; give its new field a place in fields() below");

template <typename IO>
void fields(IO& io, brawlerControlsHud::ControlsHudInput& v)
{
	io(v.scheme); io(v.view); io(v.cameraLookOn); io(v.legendOpen); io(v.legacyStickSwap);
}

static_assert(sizeof(brawlerScoreboardVisualization::ScoreboardRow) == 28u,
	"presentationRecord: ScoreboardRow changed size; give its new field a place in fields() below");

template <typename IO>
void fields(IO& io, brawlerScoreboardVisualization::ScoreboardRow& v)
{
	io(v.characterId); io(v.score); io(v.isDead); io(v.ticksUntilRespawn); io(v.swatch.r); io(v.swatch.g);
	io(v.swatch.b);
}

struct JoinScreenRow
{
	std::string label;
	std::string address;
	bool isThisPc = false;
};

template <typename IO>
void fields(IO& io, JoinScreenRow& v)
{
	io(v.label); io(v.address); io(v.isThisPc);
}

struct JoinScreenView
{
	std::string buildLabel;
	std::vector<JoinScreenRow> rows;
	brawlerJoinScreen::JoinFocusArea focusArea = brawlerJoinScreen::JoinFocusArea::List;
	std::uint64_t focusListIndex = 0u;
	std::string fieldText;
	std::string textBeforeCursor;
	bool acceptsInput = false;
	brawlerJoinScreen::JoinStatusTone statusTone = brawlerJoinScreen::JoinStatusTone::Prompt;
	std::string statusHeadline;
	std::string statusDetail;
};

template <typename IO>
void fields(IO& io, JoinScreenView& v)
{
	io(v.buildLabel); io(v.rows); io(v.focusArea); io(v.focusListIndex); io(v.fieldText); io(v.textBeforeCursor);
	io(v.acceptsInput); io(v.statusTone); io(v.statusHeadline); io(v.statusDetail);
}

static_assert(sizeof(brawlerJoinScreen::JoinListEntry) == 72u,
	"presentationRecord: JoinListEntry changed size; give its new field a place in JoinScreenRow and joinScreenViewOf()");
static_assert(sizeof(brawlerJoinScreen::JoinFocus) == 16u,
	"presentationRecord: JoinFocus changed size; give its new field a place in JoinScreenView and joinScreenViewOf()");
static_assert(sizeof(brawlerJoinScreen::JoinStatusLine) == 72u,
	"presentationRecord: JoinStatusLine changed size; give its new field a place in JoinScreenView and joinScreenViewOf()");

inline JoinScreenView joinScreenViewOf(const brawlerJoinScreen::JoinScreenModel& model, std::string_view buildLabel)
{
	JoinScreenView view;
	view.buildLabel = std::string(buildLabel);
	for (const brawlerJoinScreen::JoinListEntry& entry : model.listEntries())
		view.rows.push_back(JoinScreenRow{ entry.label, entry.address, entry.isThisPc });
	const brawlerJoinScreen::JoinFocus focus = model.focus();
	view.focusArea = focus.area;
	view.focusListIndex = focus.listIndex;
	view.fieldText = model.field().text();
	view.textBeforeCursor = std::string(model.field().textBeforeCursor());
	view.acceptsInput = model.acceptsInput();
	const brawlerJoinScreen::JoinStatusLine status = model.statusLine(buildLabel);
	view.statusTone = status.tone;
	view.statusHeadline = status.text.headline;
	view.statusDetail = status.text.detail;
	return view;
}

struct LinearColor
{
	float r = 0.f;
	float g = 0.f;
	float b = 0.f;
	float a = 0.f;
};

template <typename IO>
void fields(IO& io, LinearColor& v)
{
	io(v.r); io(v.g); io(v.b); io(v.a);
}

struct Header
{
	static constexpr std::string_view kKind = "H";
	std::uint32_t version = kFormatVersion;
	std::uint32_t netMode = 0u;
	std::string map;
};

template <typename IO>
void fields(IO& io, Header& v)
{
	io(v.version); io(v.netMode); io(v.map);
}

struct FrameStart
{
	static constexpr std::string_view kKind = "F";
	std::uint64_t frame = 0u;
	float worldDeltaSeconds = 0.f;
	double appDeltaSeconds = 0.0;
};

template <typename IO>
void fields(IO& io, FrameStart& v)
{
	io(v.frame); io(v.worldDeltaSeconds); io(v.appDeltaSeconds);
}

struct SoloCameraSeed
{
	static constexpr std::string_view kKind = "CS";
	static constexpr Seam kSeam = Seam::Camera;
	Placement where;
	std::uint32_t owner = 0u;
	double isoPitchDeg = 0.0;
	double isoYawDeg = 0.0;
	dAttackCameraBehaviour::OrbitCameraSettings settings;
	dAttackCameraBehaviour::OrbitCameraState state;
};

template <typename IO>
void fields(IO& io, SoloCameraSeed& v)
{
	fields(io, v.where); io(v.owner); io(v.isoPitchDeg); io(v.isoYawDeg); fields(io, v.settings); fields(io, v.state);
}

struct SoloCameraIntegrate
{
	static constexpr std::string_view kKind = "CI";
	static constexpr Seam kSeam = Seam::Camera;
	Placement where;
	std::uint32_t owner = 0u;
	float deltaSeconds = 0.f;
	glm::vec2 lookUnits{0.f};
	bool invertMouseX = false;
	glm::vec2 aimStick{0.f};
	bool blockLook = false;
	bool groundKnown = false;
	glm::vec3 guardUpSim{0.f};
	bool groundSupportedRaw = false;
	glm::vec3 groundUpUe{0.f};
	double isoPitchDeg = 0.0;
	double isoYawDeg = 0.0;
	dAttackCameraBehaviour::OrbitCameraSettings settings;
	dAttackCameraBehaviour::OrbitCameraInput input;
	dAttackCameraBehaviour::OrbitCameraState before;
	dAttackCameraBehaviour::OrbitCameraState after;
};

template <typename IO>
void fields(IO& io, SoloCameraIntegrate& v)
{
	fields(io, v.where); io(v.owner); io(v.deltaSeconds); io(v.lookUnits); io(v.invertMouseX); io(v.aimStick);
	io(v.blockLook); io(v.groundKnown); io(v.guardUpSim); io(v.groundSupportedRaw); io(v.groundUpUe);
	io(v.isoPitchDeg); io(v.isoYawDeg); fields(io, v.settings); fields(io, v.input); fields(io, v.before);
	fields(io, v.after);
}

struct SoloCameraBoom
{
	static constexpr std::string_view kKind = "CB";
	static constexpr Seam kSeam = Seam::Camera;
	Placement where;
	std::uint32_t owner = 0u;
	float targetPitchDeg = 0.f;
	float aspect = 0.f;
	dAttackCameraBehaviour::OrbitCameraSettings settings;
	dAttackCameraBehaviour::OrbitCameraState state;
	glm::dvec3 rotation{0.0};
	float armLength = 0.f;
	float fovBefore = 0.f;
	float fovRendered = 0.f;
	float fovAfter = 0.f;
};

template <typename IO>
void fields(IO& io, SoloCameraBoom& v)
{
	fields(io, v.where); io(v.owner); io(v.targetPitchDeg); io(v.aspect); fields(io, v.settings); fields(io, v.state);
	io(v.rotation); io(v.armLength); io(v.fovBefore); io(v.fovRendered); io(v.fovAfter);
}

struct SharedCamera
{
	static constexpr std::string_view kKind = "SC";
	static constexpr Seam kSeam = Seam::Camera;
	Placement where;
	float deltaSeconds = 0.f;
	float deadzone = 0.f;
	float stopCm = 0.f;
	float posLerp = 0.f;
	float aspect = 0.f;
	bool matchSolo = false;
	dAttackCameraBehaviour::IsoFramingSettings isoOwn{};
	dAttackCameraBehaviour::OrbitCameraSettings solo;
	bool hasCamera = false;
	float fovBefore = 0.f;
	glm::dvec3 targetRotation{0.0};
	glm::dvec3 rotationBefore{0.0};
	std::vector<glm::dvec3> positions;
	glm::dvec3 locationBefore{0.0};
	bool trackingBefore = false;
	dAttackCameraBehaviour::IsoFramingSettings framing{};
	float renderedFov = 0.f;
	float fovAfter = 0.f;
	bool rotationSet = false;
	glm::dvec3 quatXyz{0.0};
	double quatW = 0.0;
	glm::dvec3 forward{0.0};
	float halfScreenH = 0.f;
	float halfScreenV = 0.f;
	float targetDistance = 0.f;
	glm::dvec3 targetLocation{0.0};
	bool trackingAfter = false;
	bool locationSet = false;
	glm::dvec3 locationAfter{0.0};
};

template <typename IO>
void fields(IO& io, SharedCamera& v)
{
	fields(io, v.where); io(v.deltaSeconds); io(v.deadzone); io(v.stopCm); io(v.posLerp); io(v.aspect);
	io(v.matchSolo); fields(io, v.isoOwn); fields(io, v.solo); io(v.hasCamera); io(v.fovBefore);
	io(v.targetRotation); io(v.rotationBefore); io(v.positions); io(v.locationBefore); io(v.trackingBefore);
	fields(io, v.framing); io(v.renderedFov); io(v.fovAfter); io(v.rotationSet); io(v.quatXyz); io(v.quatW);
	io(v.forward); io(v.halfScreenH); io(v.halfScreenV); io(v.targetDistance); io(v.targetLocation);
	io(v.trackingAfter); io(v.locationSet); io(v.locationAfter);
}

struct VizBegin
{
	static constexpr std::string_view kKind = "VB";
	static constexpr Seam kSeam = Seam::Visualization;
	Placement where;
	std::uint32_t owner = 0u;
	float deltaSeconds = 0.f;
};

template <typename IO>
void fields(IO& io, VizBegin& v)
{
	fields(io, v.where); io(v.owner); io(v.deltaSeconds);
}

struct VizCall
{
	static constexpr std::string_view kKind = "VC";
	static constexpr Seam kSeam = Seam::Visualization;
	Placement where;
	std::uint32_t owner = 0u;
	vizDrawList::VizOp op = vizDrawList::VizOp::Line;
	std::vector<glm::vec3> points;
	std::vector<float> scalars;
	std::vector<std::uint32_t> words;
};

template <typename IO>
void fields(IO& io, VizCall& v)
{
	fields(io, v.where); io(v.owner); io(v.op); io(v.points); io(v.scalars); io(v.words);
}

struct VizEnd
{
	static constexpr std::string_view kKind = "VE";
	static constexpr Seam kSeam = Seam::Visualization;
	Placement where;
	std::uint32_t owner = 0u;
	bool drew = false;
};

template <typename IO>
void fields(IO& io, VizEnd& v)
{
	fields(io, v.where); io(v.owner); io(v.drew);
}

struct HudBegin
{
	static constexpr std::string_view kKind = "HB";
	static constexpr Seam kSeam = Seam::Hud;
	Placement where;
	std::int32_t localPlayerIndex = -1;
	bool firstLocalPlayer = false;
	std::int32_t canvasX = 0;
	std::int32_t canvasY = 0;
	std::string smallFont;
};

template <typename IO>
void fields(IO& io, HudBegin& v)
{
	fields(io, v.where); io(v.localPlayerIndex); io(v.firstLocalPlayer); io(v.canvasX); io(v.canvasY); io(v.smallFont);
}

enum class HudSectionKind : std::uint8_t
{
	Scoreboard = 1u,
	ControlsHud = 2u,
	LocalPlayerLimitNotice = 3u,
	JoinScreen = 4u,
	InputHistoryPanel = 5u,
	InputHistoryFrameMeter = 6u,
};

struct HudSection
{
	static constexpr std::string_view kKind = "HS";
	static constexpr Seam kSeam = Seam::Hud;
	Placement where;
	HudSectionKind section = HudSectionKind::Scoreboard;
	float scale = 0.f;
	float backgroundAlpha = 0.f;
	std::vector<brawlerScoreboardVisualization::ScoreboardRow> rows;
	brawlerControlsHud::ControlsHudInput controls{};
	std::string notice;
	JoinScreenView joinScreen;
};

template <typename IO>
void fields(IO& io, HudSection& v)
{
	fields(io, v.where); io(v.section); io(v.scale); io(v.backgroundAlpha); io(v.rows); fields(io, v.controls);
	io(v.notice);
	if (v.section == HudSectionKind::JoinScreen)
		fields(io, v.joinScreen);
}

struct HudMeasure
{
	static constexpr std::string_view kKind = "HM";
	static constexpr Seam kSeam = Seam::Hud;
	Placement where;
	std::string text;
	std::string font;
	float scale = 0.f;
	float width = 0.f;
	float height = 0.f;
};

template <typename IO>
void fields(IO& io, HudMeasure& v)
{
	fields(io, v.where); io(v.text); io(v.font); io(v.scale); io(v.width); io(v.height);
}

struct HudText
{
	static constexpr std::string_view kKind = "HT";
	static constexpr Seam kSeam = Seam::Hud;
	Placement where;
	std::string text;
	LinearColor color;
	float x = 0.f;
	float y = 0.f;
	std::string font;
	float scale = 0.f;
	bool scalePosition = false;
};

template <typename IO>
void fields(IO& io, HudText& v)
{
	fields(io, v.where); io(v.text); fields(io, v.color); io(v.x); io(v.y); io(v.font); io(v.scale); io(v.scalePosition);
}

struct HudRect
{
	static constexpr std::string_view kKind = "HR";
	static constexpr Seam kSeam = Seam::Hud;
	Placement where;
	LinearColor color;
	float x = 0.f;
	float y = 0.f;
	float width = 0.f;
	float height = 0.f;
};

template <typename IO>
void fields(IO& io, HudRect& v)
{
	fields(io, v.where); fields(io, v.color); io(v.x); io(v.y); io(v.width); io(v.height);
}

struct HudLine
{
	static constexpr std::string_view kKind = "HL";
	static constexpr Seam kSeam = Seam::Hud;
	Placement where;
	float startX = 0.f;
	float startY = 0.f;
	float endX = 0.f;
	float endY = 0.f;
	LinearColor color;
	float thickness = 0.f;
};

template <typename IO>
void fields(IO& io, HudLine& v)
{
	fields(io, v.where); io(v.startX); io(v.startY); io(v.endX); io(v.endY); fields(io, v.color); io(v.thickness);
}

using Record = std::variant<Header, FrameStart, SoloCameraSeed, SoloCameraIntegrate, SoloCameraBoom, SharedCamera,
	VizBegin, VizCall, VizEnd, HudBegin, HudSection, HudMeasure, HudText, HudRect, HudLine>;

class LineWriter
{
public:
	explicit LineWriter(std::string_view kind)
		: m_text(kind)
	{
	}

	template <typename T>
	void operator()(T& value)
	{
		if constexpr (std::is_same_v<T, bool>)
			number(value ? 1u : 0u);
		else if constexpr (std::is_enum_v<T>)
			number(static_cast<std::int64_t>(static_cast<std::underlying_type_t<T>>(value)));
		else if constexpr (std::is_same_v<T, float>)
			hex(std::bit_cast<std::uint32_t>(value), 8);
		else if constexpr (std::is_same_v<T, double>)
			hex(std::bit_cast<std::uint64_t>(value), 16);
		else if constexpr (std::is_integral_v<T>)
			number(static_cast<std::int64_t>(value));
		else if constexpr (std::is_same_v<T, glm::vec2>)
		{
			(*this)(value.x); (*this)(value.y);
		}
		else if constexpr (std::is_same_v<T, glm::vec3> || std::is_same_v<T, glm::dvec3>)
		{
			(*this)(value.x); (*this)(value.y); (*this)(value.z);
		}
		else if constexpr (std::is_same_v<T, std::string>)
			text(value);
		else
		{
			std::uint64_t count = value.size();
			(*this)(count);
			for (auto& element : value)
			{
				if constexpr (std::is_class_v<std::decay_t<decltype(element)>>
					&& !std::is_same_v<std::decay_t<decltype(element)>, glm::vec3>
					&& !std::is_same_v<std::decay_t<decltype(element)>, glm::dvec3>)
					fields(*this, element);
				else
					(*this)(element);
			}
		}
	}

	const std::string& line() const { return m_text; }

private:
	void number(std::int64_t value)
	{
		char buffer[32];
		const int length = std::snprintf(buffer, sizeof(buffer), " %lld", static_cast<long long>(value));
		m_text.append(buffer, static_cast<std::size_t>(length));
	}

	void hex(std::uint64_t bits, int digits)
	{
		char buffer[24];
		const int length = std::snprintf(buffer, sizeof(buffer), " %0*llx", digits, static_cast<unsigned long long>(bits));
		m_text.append(buffer, static_cast<std::size_t>(length));
	}

	void text(const std::string& value)
	{
		if (value.empty())
		{
			m_text.append(" ~");
			return;
		}
		static constexpr char kDigits[] = "0123456789abcdef";
		m_text.push_back(' ');
		for (const char c : value)
		{
			const auto byte = static_cast<unsigned char>(c);
			m_text.push_back(kDigits[byte >> 4]);
			m_text.push_back(kDigits[byte & 15u]);
		}
	}

	std::string m_text;
};

class LineReader
{
public:
	explicit LineReader(std::string_view line)
		: m_rest(line)
	{
		m_kind = next();
	}

	std::string_view kind() const { return m_kind; }
	bool ok() const { return m_ok; }
	bool atEnd() const { return m_rest.find_first_not_of(' ') == std::string_view::npos; }

	template <typename T>
	void operator()(T& value)
	{
		if constexpr (std::is_same_v<T, bool>)
		{
			const std::int64_t n = number();
			m_ok = m_ok && (n == 0 || n == 1);
			value = (n == 1);
		}
		else if constexpr (std::is_enum_v<T>)
			value = static_cast<T>(static_cast<std::underlying_type_t<T>>(number()));
		else if constexpr (std::is_same_v<T, float>)
			value = std::bit_cast<float>(static_cast<std::uint32_t>(hex(8)));
		else if constexpr (std::is_same_v<T, double>)
			value = std::bit_cast<double>(hex(16));
		else if constexpr (std::is_integral_v<T>)
			value = static_cast<T>(number());
		else if constexpr (std::is_same_v<T, glm::vec2>)
		{
			(*this)(value.x); (*this)(value.y);
		}
		else if constexpr (std::is_same_v<T, glm::vec3> || std::is_same_v<T, glm::dvec3>)
		{
			(*this)(value.x); (*this)(value.y); (*this)(value.z);
		}
		else if constexpr (std::is_same_v<T, std::string>)
			value = text();
		else
		{
			std::uint64_t count = 0u;
			(*this)(count);
			value.clear();
			for (std::uint64_t index = 0u; m_ok && index < count; ++index)
			{
				auto& element = value.emplace_back();
				if constexpr (std::is_class_v<std::decay_t<decltype(element)>>
					&& !std::is_same_v<std::decay_t<decltype(element)>, glm::vec3>
					&& !std::is_same_v<std::decay_t<decltype(element)>, glm::dvec3>)
					fields(*this, element);
				else
					(*this)(element);
			}
		}
	}

private:
	std::string_view next()
	{
		const std::size_t begin = m_rest.find_first_not_of(' ');
		if (begin == std::string_view::npos)
		{
			m_ok = false;
			m_rest = {};
			return {};
		}
		std::size_t end = m_rest.find(' ', begin);
		if (end == std::string_view::npos)
			end = m_rest.size();
		const std::string_view token = m_rest.substr(begin, end - begin);
		m_rest.remove_prefix(end);
		return token;
	}

	std::int64_t number()
	{
		const std::string_view token = next();
		std::int64_t value = 0;
		const auto [end, error] = std::from_chars(token.data(), token.data() + token.size(), value);
		m_ok = m_ok && error == std::errc() && end == token.data() + token.size();
		return value;
	}

	std::uint64_t hex(std::size_t digits)
	{
		const std::string_view token = next();
		std::uint64_t value = 0u;
		const auto [end, error] = std::from_chars(token.data(), token.data() + token.size(), value, 16);
		m_ok = m_ok && token.size() == digits && error == std::errc() && end == token.data() + token.size();
		return value;
	}

	std::string text()
	{
		const std::string_view token = next();
		std::string value;
		if (token == "~")
			return value;
		m_ok = m_ok && token.size() % 2u == 0u && !token.empty();
		for (std::size_t index = 0u; m_ok && index + 1u < token.size(); index += 2u)
		{
			unsigned int byte = 0u;
			const auto [end, error] = std::from_chars(token.data() + index, token.data() + index + 2u, byte, 16);
			m_ok = m_ok && error == std::errc() && end == token.data() + index + 2u;
			value.push_back(static_cast<char>(byte));
		}
		return value;
	}

	std::string_view m_rest;
	std::string_view m_kind;
	bool m_ok = true;
};

template <typename RecordT>
std::string encode(RecordT record)
{
	LineWriter writer(RecordT::kKind);
	fields(writer, record);
	return writer.line();
}

namespace detail
{

template <std::size_t Index = 0u>
std::optional<Record> decodeAs(LineReader& reader)
{
	if constexpr (Index == std::variant_size_v<Record>)
		return std::nullopt;
	else
	{
		using RecordT = std::variant_alternative_t<Index, Record>;
		if (reader.kind() != RecordT::kKind)
			return decodeAs<Index + 1u>(reader);
		RecordT record;
		fields(reader, record);
		if (!reader.ok() || !reader.atEnd())
			return std::nullopt;
		return Record(std::move(record));
	}
}

} // namespace detail

inline std::optional<Record> decode(std::string_view line)
{
	LineReader reader(line);
	if (!reader.ok())
		return std::nullopt;
	return detail::decodeAs(reader);
}

} // namespace presentationRecord
