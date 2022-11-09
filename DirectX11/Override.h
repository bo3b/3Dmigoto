#pragma once

#include <DirectXMath.h>
#include <d3d11_1.h>
#include <vector>

#include "util.h"
#include "Input.h"
#include "HackerDevice.h"

enum class KeyOverrideType {
	INVALID = -1,
	ACTIVATE,
	HOLD,
	TOGGLE,
	CYCLE,
};
static EnumName_t<const wchar_t *, KeyOverrideType> KeyOverrideTypeNames[] = {
	{L"activate", KeyOverrideType::ACTIVATE},
	{L"hold", KeyOverrideType::HOLD},
	{L"toggle", KeyOverrideType::TOGGLE},
	{L"cycle", KeyOverrideType::CYCLE},
	{NULL, KeyOverrideType::INVALID} // End of list marker
};

enum class TransitionType {
	INVALID = -1,
	LINEAR,
	COSINE,
};
static EnumName_t<const char *, TransitionType> TransitionTypeNames[] = {
	{"linear", TransitionType::LINEAR},
	{"cosine", TransitionType::COSINE},
	{NULL, TransitionType::INVALID} // End of list marker
};

struct OverrideParam
{
	int idx;
	float DirectX::XMFLOAT4::*component;

	OverrideParam(int idx, float DirectX::XMFLOAT4::*component)
	{
		this->idx = idx;
		this->component = component;
	}

	char chr() const
	{
		// Oh come on C++, a pointer to member is just an offset you
		// could test directly... Fine, let's dance:
		switch ((uintptr_t)&((DirectX::XMFLOAT4*)(NULL)->*component)) {
			case (offsetof(DirectX::XMFLOAT4, x)): return 'x';
			case (offsetof(DirectX::XMFLOAT4, y)): return 'y';
			case (offsetof(DirectX::XMFLOAT4, z)): return 'z';
			case (offsetof(DirectX::XMFLOAT4, w)): return 'w';
		}
		return '?';
	};
};
static inline bool operator<(const OverrideParam &lhs, const OverrideParam &rhs)
{
	if (lhs.idx != rhs.idx)
		return (lhs.idx < rhs.idx);
	return ((uintptr_t)&((DirectX::XMFLOAT4*)(NULL)->*(lhs.component)) <
	        (uintptr_t)&((DirectX::XMFLOAT4*)(NULL)->*(rhs.component)));
}
typedef std::map<OverrideParam, CommandListExpression> OverrideParams;
typedef std::map<Variable*, CommandListExpression> OverrideVars;

class OverrideBase
{
public:
	virtual void ParseIniSection(LPCWSTR section) = 0;
};

class Override : public virtual OverrideBase
{
private:
	int transition, release_transition;
	TransitionType transition_type, release_transition_type;

	CommandList activate_command_list;
	CommandList deactivate_command_list;
protected:
	bool active;
	bool is_conditional;
	CommandListExpression condition;

public:
	OverrideParams mOverrideParams;
	OverrideVars mOverrideVars;
	bool mPersistSeparation;
	bool mPersistConvergence;
	bool mOverrideSeparation;
	bool mOverrideConvergence;
	CommandListExpression mSeparation;
	CommandListExpression mConvergence;

	std::map<OverrideParam, float> mSavedParams;
	std::map<Variable*, float> mSavedVars;
	float mUserSeparation;
	float mUserConvergence;

	Override();
	Override(OverrideParams *params, OverrideVars *vars, bool overrideSeparation, bool overrideConvergence, bool persistSeparation, bool persistConvergence, CommandListExpression separation,
		 CommandListExpression convergence, int transition, int release_transition,
		 TransitionType transition_type,
		 TransitionType release_transition_type,
		 bool is_conditional, CommandListExpression condition,
		 CommandList activate_command_list, CommandList deactivate_command_list) :
		mOverrideSeparation(overrideSeparation),
		mOverrideConvergence(overrideConvergence),
		mPersistSeparation(persistSeparation),
		mPersistConvergence(persistConvergence),
		mSeparation(separation),
		mConvergence(convergence),
		transition(transition),
		release_transition(release_transition),
		transition_type(transition_type),
		release_transition_type(release_transition_type),
		is_conditional(is_conditional),
		condition(condition),
		activate_command_list(activate_command_list),
		deactivate_command_list(deactivate_command_list)
	{
		mOverrideParams = *params;
		mOverrideVars = *vars;
	}

	void ParseIniSection(LPCWSTR section) override;
	template<class HackerDevice, class HackerContext>
	void _Activate(HackerDevice *device, bool override_has_deactivate_condition);
	template<class HackerDevice, class HackerContext>
	void Activating(HackerDevice* device, bool override_has_deactivate_condition);
	virtual void Activate(HackerDevice* device, bool override_has_deactivate_condition);
	virtual void Activate(HackerDeviceDirectMode* device, bool override_has_deactivate_condition);
	template<class HackerDevice>
	void Deactivate(HackerDevice *device);
	template<class HackerDevice, class HackerContext>
	void Toggle(HackerDevice *device);
	bool MatchesCurrent(HackerDevice *device);
	bool MatchesCurrent(HackerDeviceDirectMode* device);
	template<class HackerDevice, class HackerContext>
	void Update(HackerDevice* device);
};

class KeyOverrideBase : public virtual OverrideBase, public InputListener
{
};

class KeyOverride : public KeyOverrideBase, public Override
{
private:
	KeyOverrideType type;

public:
	KeyOverride(KeyOverrideType type) :
		Override(),
		type(type)
	{}
	KeyOverride(KeyOverrideType type, OverrideParams *params, OverrideVars *vars, bool overrideSeparation, bool overrideConvergence, bool persistSeparation, bool persistConvergence,
			CommandListExpression separation, CommandListExpression convergence,
			int transition, int release_transition,
			TransitionType transition_type,
			TransitionType release_transition_type,
			bool is_conditional, CommandListExpression condition,
			CommandList activate_command_list, CommandList deactivate_command_list) :
		Override(params, vars, overrideSeparation, overrideConvergence, persistSeparation, persistConvergence, separation, convergence,
				transition, release_transition,
				transition_type, release_transition_type,
				is_conditional, condition,
				activate_command_list, deactivate_command_list),
		type(type)
	{}

	void DownEvent(HackerDevice *device);
	void DownEvent(HackerDeviceDirectMode* device);
	void UpEvent(HackerDevice *device);
	void UpEvent(HackerDeviceDirectMode* device);
#pragma warning(suppress : 4250) // Suppress ParseIniSection inheritance via dominance warning
};

class KeyOverrideCycle : public KeyOverrideBase
{
private:
	std::vector<class KeyOverride> presets;
	int current;
	bool wrap;
	bool smart;
public:
	KeyOverrideCycle() :
		current(-1),
		wrap(true),
		smart(true)
	{}

	void ParseIniSection(LPCWSTR section) override;
	void DownEvent(HackerDevice *device);
	void DownEvent(HackerDeviceDirectMode* device);
	void BackEvent(HackerDevice *device);
	void BackEvent(HackerDeviceDirectMode* device);
	void UpdateCurrent(HackerDevice *device);
	void UpdateCurrent(HackerDeviceDirectMode* device);
};

class KeyOverrideCycleBack : public InputListener
{
	shared_ptr<KeyOverrideCycle> cycle;
public:
	KeyOverrideCycleBack(shared_ptr<KeyOverrideCycle> cycle) :
		cycle(cycle)
	{}

	void DownEvent(HackerDevice *device);
	void DownEvent(HackerDeviceDirectMode* device);
};

class PresetOverride : public Override
{
private:
	bool triggered;
	bool excluded;
	unordered_set<CommandListCommand*> triggers_this_frame;
	int delay;
	bool delayed;
	ULONGLONG delayed_time;
public:
	PresetOverride() :
		Override(),
		triggered(false),
		excluded(false),
		unique_triggers_required(0), 
		delay(0),
		delayed(false),
		delayed_time(0)
	{}
	void ParseIniSection(LPCWSTR section) override;
	template<class HackerDevice, class HackerContext>
	void _Activate(HackerDevice* device, bool override_has_deactivate_condition);
	void Activate(HackerDevice* device, bool override_has_deactivate_condition) override;
	void Activate(HackerDeviceDirectMode* device, bool override_has_deactivate_condition) override;
	void Trigger(CommandListCommand *triggered_from);
	void Exclude();
	template<class HackerDevice, class HackerContext>
	void Update(HackerDevice *device);

	unsigned unique_triggers_required;
};

// Sorted map so that if multiple presets affect the same thing the results
// will be consistent:
typedef std::map<std::wstring, class PresetOverride> PresetOverrideMap;
extern PresetOverrideMap presetOverrides;

struct OverrideTransitionParam
{
	float start;
	float target;
	ULONGLONG activation_time;
	int time;
	TransitionType transition_type;

	OverrideTransitionParam() :
		start(FLT_MAX),
		target(FLT_MAX),
		activation_time(0),
		time(-1),
		transition_type(TransitionType::LINEAR)
	{}
};

class OverrideTransition
{
public:
	std::map<OverrideParam, OverrideTransitionParam> params;
	std::map<Variable*, OverrideTransitionParam> vars;
	OverrideTransitionParam separation, convergence;

	void ScheduleTransition(HackerDevice *wrapper,
			float target_separation, float target_convergence,
			OverrideParams *targets, OverrideVars *vars,
			int time, TransitionType transition_type);
	void ScheduleTransition(HackerDeviceDirectMode* wrapper,
		float target_separation, float target_convergence,
		OverrideParams* targets, OverrideVars* vars,
		int time, TransitionType transition_type);
	void ScheduleTransition(HackerDevice* wrapper,
		float target_separation, float target_convergence,
		std::map<OverrideParam, float>* targets, std::map<Variable*, float>* vars,
		int time, TransitionType transition_type);
	void ScheduleTransition(HackerDeviceDirectMode* wrapper,
		float target_separation, float target_convergence,
		std::map<OverrideParam, float>* targets, std::map<Variable*, float>* vars,
		int time, TransitionType transition_type);
	void UpdatePresets(HackerDevice *wrapper);
	void UpdatePresets(HackerDeviceDirectMode* wrapper);
	void OverrideTransition::UpdateTransitions(HackerDevice *wrapper);
	void OverrideTransition::UpdateTransitions(HackerDeviceDirectMode* wrapper);
	void Stop();
};

// This struct + class provides a global save for each of the overridable
// parameters. It is used to ensure that after all toggle and hold type
// bindings are released that the final value that is restored matches the
// original value. The local saves in each individual override do not guarantee
// this.
class OverrideGlobalSaveParam
{
private:
	float save;
	int refcount;
public:
	OverrideGlobalSaveParam();

	float Reset();
	void Save(float val);
	int Restore(float *val);
};

class OverrideGlobalSave
{
public:
	std::map<OverrideParam, OverrideGlobalSaveParam> params;
	std::map<Variable*, OverrideGlobalSaveParam> vars;
	OverrideGlobalSaveParam separation, convergence;

	void Reset(HackerDevice* wrapper);
	void Reset(HackerDeviceDirectMode* wrapper);
	void Save(HackerDevice *wrapper, Override *preset);
	void Save(HackerDeviceDirectMode* wrapper, Override* preset);
	void Restore(Override *preset);
};

// We only use a single transition instance to simplify the edge cases and
// answer what happens when we have overlapping transitions - there can only be
// one active transition for each parameter.
extern OverrideTransition CurrentTransition;
extern OverrideGlobalSave OverrideSave;
