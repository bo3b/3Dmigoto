#include "Override.h"

#include "Globals.h"
#include "D3D11Wrapper.h"
#include "IniHandler.h"

#define _USE_MATH_DEFINES
#include <math.h>
#include <strsafe.h>
#include <algorithm>
#include "HackerDXGI.h"
PresetOverrideMap presetOverrides;

OverrideTransition CurrentTransition;
OverrideGlobalSave OverrideSave;

Override::Override()
{
	// It's important for us to know if any are actively in use or not, so setting them
	// to FloatMax by default allows us to know when they are unused or invalid.
	// We are using FloatMax now instead of infinity, to avoid compiler warnings.
	mOverrideSeparation = false;// FLT_MAX;
	mOverrideConvergence = false;// FLT_MAX;

	mUserSeparation = FLT_MAX;
	mUserConvergence = FLT_MAX;

	is_conditional = false;

	active = false;
}

void Override::ParseIniSection(LPCWSTR section)
{
	IniSectionVector *section_vec = NULL;
	IniSectionVector::iterator entry;
	Variable *var = NULL;
	float DirectX::XMFLOAT4::*param_component;
	int param_idx;
	CommandListExpression expression;
	//float val;
	wchar_t buf[MAX_PATH];
	wstring ini_namespace;
	wchar_t separation[MAX_PATH], convergence[MAX_PATH];

	get_section_namespace(section, &ini_namespace);

	mOverrideSeparation = false;
	mPersistSeparation = false;
	if (GetIniStringAndLog(section, L"persist separation", 0, separation, MAX_PATH)) {
		wstring sseparation(separation);
		// Expressions are case insensitive:
		std::transform(sseparation.begin(), sseparation.end(), sseparation.begin(), ::towlower);
		if (mSeparation.parse(&sseparation, &ini_namespace, NULL)) {
			mOverrideSeparation = true;
			mPersistSeparation = true;
			G->dm_separation_persist = true;
		}
	}else if (GetIniStringAndLog(section, L"separation", 0, separation, MAX_PATH)) {
		wstring sseparation(separation);
		// Expressions are case insensitive:
		std::transform(sseparation.begin(), sseparation.end(), sseparation.begin(), ::towlower);
		if (mSeparation.parse(&sseparation, &ini_namespace, NULL))
			mOverrideSeparation = true;
	}
	mOverrideConvergence = false;
	mPersistConvergence = false;
	if (GetIniStringAndLog(section, L"persist convergence", 0, convergence, MAX_PATH)) {
		wstring sconvergence(convergence);
		// Expressions are case insensitive:
		std::transform(sconvergence.begin(), sconvergence.end(), sconvergence.begin(), ::towlower);
		if (mConvergence.parse(&sconvergence, &ini_namespace, NULL)) {
			mOverrideConvergence = true;
			mPersistConvergence = true;
			G->dm_convergence_persist = true;
		}
	}else if (GetIniStringAndLog(section, L"convergence", 0, convergence, MAX_PATH)) {
		wstring sconvergence(convergence);
		// Expressions are case insensitive:
		std::transform(sconvergence.begin(), sconvergence.end(), sconvergence.begin(), ::towlower);
		if (mConvergence.parse(&sconvergence, &ini_namespace, NULL))
			mOverrideConvergence = true;
	}

	//mOverrideSeparation = GetIniFloat(section, L"separation", FLT_MAX, NULL);
	//mOverrideConvergence = GetIniFloat(section, L"convergence", FLT_MAX, NULL);

	GetIniSection(&section_vec, section);
	for (entry = section_vec->begin(); entry < section_vec->end(); entry++) {
		if (ParseIniParamName(entry->first.c_str(), &param_idx, &param_component)) {
			if (expression.parse(&entry->second, &entry->ini_namespace, nullptr)) {
				// Reserve space in IniParams for this variable:
				G->iniParamsReserved = max(G->iniParamsReserved, param_idx + 1);

				mOverrideParams[OverrideParam(param_idx, param_component)] = expression;
			}
		} else if (entry->first.c_str()[0] == L'$') {
			if (!parse_command_list_var_name(entry->first.c_str(), &entry->ini_namespace, &var)) {
				LogOverlay(LOG_WARNING, "WARNING: Undeclared variable %S\n", entry->first.c_str());
				continue;
			}

			if (expression.parse(&entry->second, &entry->ini_namespace, nullptr)) {
				mOverrideVars[var] = expression;
			}
		}
		else if (parse_command_list_ini_global_name(entry->first.c_str(), &entry->ini_namespace, &var) || parse_command_list_persistent_ini_global_name(entry->first.c_str(), &entry->ini_namespace, &var))
		{
			if (expression.parse(&entry->second, &entry->ini_namespace, nullptr)) {
				mOverrideVars[var] = expression;
			}
		}
	}

	transition = GetIniInt(section, L"transition", 0, NULL);
	release_transition = GetIniInt(section, L"release_transition", 0, NULL);

	transition_type = GetIniEnumClass(section, L"transition_type", TransitionType::LINEAR, NULL, TransitionTypeNames);
	release_transition_type = GetIniEnumClass(section, L"release_transition_type", TransitionType::LINEAR, NULL, TransitionTypeNames);

	if (GetIniStringAndLog(section, L"condition", 0, buf, MAX_PATH)) {
		wstring sbuf(buf);
		// Expressions are case insensitive:
		std::transform(sbuf.begin(), sbuf.end(), sbuf.begin(), ::towlower);

		if (!condition.parse(&sbuf, &ini_namespace, NULL)) {
			LogOverlay(LOG_WARNING, "WARNING: Invalid condition=\"%S\"\n", buf);
		} else {
			is_conditional = true;
		}
	}

	// The keys/presets sections have too much conflicting syntax to be
	// turned into a command list (at least not easily - transitions &
	// cycles are the ones that complicate matters), but we still want to
	// be able to trigger command lists on keys, so we allow for a run
	// command to trigger a command list. Since this run command is a
	// subset of the command list syntax it does not itself make it any
	// harder to turn the entire section into a command list if we wanted
	// to in the future, provided we can deal with the other problems.
	if (GetIniStringAndLog(section, L"run", NULL, buf, MAX_PATH)) {
		wstring sbuf(buf);

		if (!ParseRunExplicitCommandList(section, L"run", &sbuf, NULL, &activate_command_list, &deactivate_command_list, &ini_namespace))
			LogOverlay(LOG_WARNING, "WARNING: Invalid run=\"%S\"\n", sbuf.c_str());
	}
}

void Override::Activate(HackerDevice* device, bool override_has_deactivate_condition)
{
	_Activate<HackerDevice, HackerContext>(device, override_has_deactivate_condition);
}

void Override::Activate(HackerDeviceDirectMode* device, bool override_has_deactivate_condition)
{
	_Activate<HackerDeviceDirectMode, HackerContextDirectMode>(device, override_has_deactivate_condition);
}

struct KeyOverrideCycleParam
{
	std::string cur;
	std::string buf;
	const char *ptr;

	KeyOverrideCycleParam() :
		ptr(NULL)
	{}

	bool next()
	{
		const char *t1, *t2;

		if (!ptr)
			ptr = buf.c_str();

		// Done?
		if (!*ptr)
			return false;

		// Skip over whitespace:
		for (; *ptr == ' '; ptr++) {}

		// Mark start of current entry:
		t1 = ptr;

		// Scan until the next comma or end of string:
		for (; *ptr && *ptr != ','; ptr++) {}

		// Scan backwards over any trailing whitespace in this entry:
		for (t2 = ptr - 1; t2 >= t1 && *t2 == ' '; t2--) {}

		// If it's a comma advance to the next item:
		if (*ptr == ',')
			ptr++;

		// Extract this entry:
		cur = std::string{t1, (uintptr_t)(++t2 - t1)};

		return true;
	}

	void log(const wchar_t *name)
	{
		if (!cur.empty())
			LogInfoNoNL(" %S=%s", name, cur.c_str());
	}

	float as_float(float default)
	{
		float val;
		int n;

		n = sscanf_s(cur.c_str(), "%f", &val);
		if (!n || n == EOF) {
			// Blank entry
			return default;
		}
		return val;
	}

	int as_int(int default)
	{
		int val;
		int n;

		n = sscanf_s(cur.c_str(), "%i", &val);
		if (!n || n == EOF) {
			// Blank entry
			return default;
		}
		return val;
	}

	template <class T1, class T2>
	T2 as_enum(EnumName_t<T1, T2> *enum_names, T2 default)
	{
		T2 val;

		if (cur.empty()) {
			// Blank entry
			return default;
		}

		val = lookup_enum_val<T1, T2>(enum_names, cur.c_str(), (T2)-1);
		if (val == (T2)-1) {
			LogOverlay(LOG_WARNING, "WARNING: Unmatched value \"%s\"\n", cur.c_str());
			return default;
		}

		return val;
	}

	bool as_expression(LPCWSTR section, CommandListExpression *expression)
	{
		wstring scur(cur.begin(), cur.end());
		wstring ini_namespace;

		if (cur.empty()) {
			// Blank entry
			return false;
		}

		get_section_namespace(section, &ini_namespace);

		// Expressions are case insensitive:
		std::transform(scur.begin(), scur.end(), scur.begin(), ::towlower);

		if (!expression->parse(&scur, &ini_namespace, NULL)) {
			LogOverlay(LOG_WARNING, "WARNING: Invalid condition=\"%s\"\n", cur.c_str());
			return false;
		}

		return true;
	}

	void as_run_command(LPCWSTR section, CommandList *pre_command_list, CommandList *deactivate_command_list)
	{
		wstring scur(cur.begin(), cur.end());
		wstring ini_namespace;

		if (cur.empty()) {
			// Blank entry
			return;
		}

		get_section_namespace(section, &ini_namespace);

		if (!ParseRunExplicitCommandList(section, L"run", &scur, NULL, pre_command_list, deactivate_command_list, &ini_namespace))
			LogOverlay(LOG_WARNING, "WARNING: Invalid run=\"%s\"\n", cur.c_str());
	}
};

void KeyOverrideCycle::ParseIniSection(LPCWSTR section)
{
	std::map<OverrideParam, struct KeyOverrideCycleParam> param_bufs;
	std::map<OverrideParam, struct KeyOverrideCycleParam>::iterator j;
	std::map<Variable*, struct KeyOverrideCycleParam> var_bufs;
	std::map<Variable*, struct KeyOverrideCycleParam>::iterator k;
	struct KeyOverrideCycleParam separation, convergence;
	struct KeyOverrideCycleParam transition, release_transition;
	struct KeyOverrideCycleParam transition_type, release_transition_type;
	struct KeyOverrideCycleParam condition;
	struct KeyOverrideCycleParam run;
	bool not_done = true;
	int i;
	wchar_t buf[8];
	OverrideParams params;
	OverrideVars vars;
	bool is_conditional;
	CommandListExpression condition_expression;
	CommandList activate_command_list, deactivate_command_list;
	IniSectionVector *section_vec = NULL;
	IniSectionVector::iterator entry;
	Variable *var = NULL;
	float DirectX::XMFLOAT4::*param_component;
	int param_idx;
	//float val;
	CommandListExpression expression;

	wrap = GetIniBool(section, L"wrap", true, NULL);
	smart = GetIniBool(section, L"smart", true, NULL);

	GetIniSection(&section_vec, section);
	for (entry = section_vec->begin(); entry < section_vec->end(); entry++) {
		if (ParseIniParamName(entry->first.c_str(), &param_idx, &param_component)) {
			// Reserve space in IniParams for this variable:
			G->iniParamsReserved = max(G->iniParamsReserved, param_idx + 1);

			GetIniString(section, entry->first.c_str(), 0, &param_bufs[OverrideParam(param_idx, param_component)].buf);
		} else if (entry->first.c_str()[0] == L'$') {
			if (!parse_command_list_var_name(entry->first.c_str(), &entry->ini_namespace, &var)) {
				LogOverlay(LOG_WARNING, "WARNING: Undeclared variable %S\n", entry->first.c_str());
				continue;
			}

			GetIniString(section, entry->first.c_str(), 0, &var_bufs[var].buf);
		}
		else if (parse_command_list_ini_global_name(entry->first.c_str(), &entry->ini_namespace, &var) || parse_command_list_persistent_ini_global_name(entry->first.c_str(), &entry->ini_namespace, &var))
		{
			GetIniString(section, entry->first.c_str(), 0, &var_bufs[var].buf);
		}
	}
	bool persistSeparation = false;
	bool persistConvergence = false;
	if (GetIniString(section, L"persist separation", 0, &separation.buf)) {
		persistSeparation = true;
		G->dm_separation_persist = true;
	}
	else
		GetIniString(section, L"separation", 0, &separation.buf);
	if (GetIniString(section, L"persist convergence", 0, &convergence.buf)) {
		persistConvergence = true;
		G->dm_convergence_persist = true;
	}
	else
		GetIniString(section, L"convergence", 0, &convergence.buf);
	GetIniString(section, L"transition", 0, &transition.buf);
	GetIniString(section, L"release_transition", 0, &release_transition.buf);
	GetIniString(section, L"transition_type", 0, &transition_type.buf);
	GetIniString(section, L"release_transition_type", 0, &release_transition_type.buf);
	GetIniString(section, L"condition", 0, &condition.buf);
	GetIniString(section, L"run", 0, &run.buf);

	for (i = 1; not_done; i++) {
		not_done = false;

		for (j = param_bufs.begin(); j != param_bufs.end(); j++)
			not_done = j->second.next() || not_done;

		for (k = var_bufs.begin(); k != var_bufs.end(); k++)
			not_done = k->second.next() || not_done;

		not_done = separation.next() || not_done;
		not_done = convergence.next() || not_done;
		not_done = transition.next() || not_done;
		not_done = release_transition.next() || not_done;
		not_done = transition_type.next() || not_done;
		not_done = release_transition_type.next() || not_done;
		not_done = condition.next() || not_done;
		not_done = run.next() || not_done;

		if (!not_done)
			break;

		LogInfoNoNL("  Cycle %i:", i);
		params.clear();
		for (j = param_bufs.begin(); j != param_bufs.end(); j++) {
			if (j->second.as_expression(section, &expression))
			{
				StringCchPrintf(buf, 8, L"%c%.0i", j->first.chr(), j->first.idx);
				j->second.log(buf);
				params[j->first] = expression;
			}
		}
		vars.clear();
		for (k = var_bufs.begin(); k != var_bufs.end(); k++) {
			if (k->second.as_expression(section, &expression))
			{
				k->second.log(k->first->name.c_str());
				vars[k->first] = expression;
			}
		}

		is_conditional = condition.as_expression(section, &condition_expression);
		run.as_run_command(section, &activate_command_list, &deactivate_command_list);

		separation.log(L"separation");
		convergence.log(L"convergence");
		transition.log(L"transition");
		release_transition.log(L"release_transition");
		transition_type.log(L"transition_type");
		release_transition_type.log(L"release_transition_type");
		condition.log(L"condition");
		run.log(L"run");
		LogInfo("\n");

		bool overrideSeparation = false;
		bool overrideConvergence = false;
		CommandListExpression _separation, _convergence;
		if (separation.as_expression(section, &_separation))
			overrideSeparation = true;
		if (convergence.as_expression(section, &_convergence))
			overrideConvergence = true;
		presets.push_back(KeyOverride(KeyOverrideType::CYCLE, &params, &vars, overrideSeparation, overrideConvergence, persistSeparation, persistConvergence,
			_separation, _convergence,
			transition.as_int(0), release_transition.as_int(0),
			transition_type.as_enum<const char *, TransitionType>(TransitionTypeNames, TransitionType::LINEAR),
			release_transition_type.as_enum<const char *, TransitionType>(TransitionTypeNames, TransitionType::LINEAR),
			is_conditional, condition_expression, activate_command_list, deactivate_command_list));
	}
}
bool Override::MatchesCurrent(HackerDevice *device)
{
	OverrideParams::iterator i;
	OverrideVars::iterator j;
	NvAPI_Status err;
	float val;

	for (i = begin(mOverrideParams); i != end(mOverrideParams); i++) {
		std::map<OverrideParam, OverrideTransitionParam>::iterator transition = CurrentTransition.params.find(i->first);
		if (transition != CurrentTransition.params.end() && transition->second.time != -1)
			val = transition->second.target;
		else
			val = G->iniParams[i->first.idx].*i->first.component;

		if (i->second.evaluate<HackerDevice, HackerContext>(nullptr, device) != val)
			return false;
	}

	for (j = begin(mOverrideVars); j != end(mOverrideVars); j++) {
		std::map<Variable*, OverrideTransitionParam>::iterator transition = CurrentTransition.vars.find(j->first);
		if (transition != CurrentTransition.vars.end() && transition->second.time != -1)
			val = transition->second.target;
		else
			val = *(j->first->get_pval());

		if (j->second.evaluate<HackerDevice, HackerContext>(nullptr, device) != val)
			return false;
	}

	if (mOverrideSeparation) {
		if (CurrentTransition.separation.time != -1) {
			val = CurrentTransition.separation.target;
		} else {
			err = Profiling::NvAPI_Stereo_GetSeparation(device->mStereoHandle, &val);
			if (err != NVAPI_OK) {
				LogDebug("    Stereo_GetSeparation failed: %i\n", err);
				val = mSeparation.evaluate<HackerDevice, HackerContext>(nullptr, device);
			}
		}

		// nvapi calls can alter the value we set (e.g. 4 -> 3.99999952),
		// and 0 is special cased to 1% (unless StereoFullHKConfig is set,
		// bizarrely), so compare within a small tollerance, special
		// casing 0% (TODO: maybe search for closest match):
		float sep = mSeparation.evaluate<HackerDevice, HackerContext>(nullptr, device);
		LogDebug("Comparing separation: %.9g nvapi: %.9g\n", sep, val);
		if (sep == 0) {
			if (abs(sep - val) > 1.01)
				return false;
		} else if (abs(sep - val) > 0.01)
			return false;
	}
	if (mOverrideConvergence) {
		if (CurrentTransition.convergence.time != -1) {
			val = CurrentTransition.convergence.target;
		} else {
			err = Profiling::NvAPI_Stereo_GetConvergence(device->mStereoHandle, &val);
			if (err != NVAPI_OK) {
				LogDebug("    Stereo_GetConvergence failed: %i\n", err);
				val = mConvergence.evaluate<HackerDevice, HackerContext>(nullptr, device);
			}
		}

		// nvapi calls can alter the value we set (e.g. 0 -> 0.00100000005)
		// and we can't rely on the entire 24 bits of precision, so compare
		// within a small tollerance (TODO: maybe search for closest match):
		float conv = mConvergence.evaluate<HackerDevice, HackerContext>(nullptr, device);
		LogDebug("Comparing convergence: %.9g nvapi: %.9g\n", conv, val);
		if (abs(conv - val) > 0.01)
			return false;
	}

	return true;
}
bool Override::MatchesCurrent(HackerDeviceDirectMode* device)
{
	OverrideParams::iterator i;
	OverrideVars::iterator j;
	float val;

	for (i = begin(mOverrideParams); i != end(mOverrideParams); i++) {
		std::map<OverrideParam, OverrideTransitionParam>::iterator transition = CurrentTransition.params.find(i->first);
		if (transition != CurrentTransition.params.end() && transition->second.time != -1)
			val = transition->second.target;
		else
			val = G->iniParams[i->first.idx].*i->first.component;

		if (i->second.evaluate<HackerDeviceDirectMode, HackerContextDirectMode>(nullptr, device) != val)
			return false;
	}

	for (j = begin(mOverrideVars); j != end(mOverrideVars); j++) {
		std::map<Variable*, OverrideTransitionParam>::iterator transition = CurrentTransition.vars.find(j->first);
		if (transition != CurrentTransition.vars.end() && transition->second.time != -1)
			val = transition->second.target;
		else
			val = *(j->first->get_pval());

		if (j->second.evaluate<HackerDeviceDirectMode, HackerContextDirectMode>(nullptr, device) != val)
			return false;
	}

	if (mOverrideSeparation) {
		if (CurrentTransition.separation.time != -1) {
			val = CurrentTransition.separation.target;
		}
		else {
			val = G->dm_separation;

		}

		float sep = mSeparation.evaluate<HackerDeviceDirectMode, HackerContextDirectMode>(nullptr, device);
		LogDebug("Comparing separation: %.9g current: %.9g\n", sep, val);
		if (sep != val)
			return false;
	}
	if (mOverrideConvergence) {
		if (CurrentTransition.convergence.time != -1) {
			val = CurrentTransition.convergence.target;
		}
		else {
			val = G->dm_convergence;

		}

		float conv = mConvergence.evaluate<HackerDeviceDirectMode, HackerContextDirectMode>(nullptr, device);
		LogDebug("Comparing convergence: %.9g current: %.9g\n", conv, val);
		if (conv != val)
			return false;
	}

	return true;
}
void KeyOverrideCycle::UpdateCurrent(HackerDevice *device)
{
	// If everything in the current preset matches reality or the current
	// transition target we are good:
	if (current >= 0 && (size_t)current < presets.size() && presets[current].MatchesCurrent(device))
		return;

	// The current preset doesn't match reality - we've got out of sync.
	// Search for any other presets that do match:
	for (unsigned i = 0; i < presets.size(); i++) {
		if (i != current && presets[i].MatchesCurrent(device)) {
			LogInfo("Resynced key cycle: %i -> %i\n", current, i);
			current = i;
			return;
		}
	}
}
void KeyOverrideCycle::UpdateCurrent(HackerDeviceDirectMode* device)
{
	// If everything in the current preset matches reality or the current
	// transition target we are good:
	if (current >= 0 && (size_t)current < presets.size() && presets[current].MatchesCurrent(device))
		return;

	// The current preset doesn't match reality - we've got out of sync.
	// Search for any other presets that do match:
	for (unsigned i = 0; i < presets.size(); i++) {
		if (i != current && presets[i].MatchesCurrent(device)) {
			LogInfo("Resynced key cycle: %i -> %i\n", current, i);
			current = i;
			return;
		}
	}
}
void KeyOverrideCycle::DownEvent(HackerDevice *device)
{
	if (presets.empty())
		return;

	if (smart)
		UpdateCurrent(device);

	if (current == -1)
		current = 0;
	else if (wrap)
		current = (current + 1) % presets.size();
	else if ((unsigned)current < presets.size() - 1)
		current++;
	else
		return;

	presets[current].Activate(device, false);
}

void KeyOverrideCycle::DownEvent(HackerDeviceDirectMode* device)
{
	if (presets.empty())
		return;

	if (smart)
		UpdateCurrent(device);

	if (current == -1)
		current = 0;
	else if (wrap)
		current = (current + 1) % presets.size();
	else if ((unsigned)current < presets.size() - 1)
		current++;
	else
		return;

	presets[current].Activate(device, false);
}

void KeyOverrideCycle::BackEvent(HackerDevice *device)
{
	if (presets.empty())
		return;

	if (smart)
		UpdateCurrent(device);

	if (current == -1)
		current = (int)presets.size() - 1;
	else if (wrap)
		current = (int)(current ? current : presets.size()) - 1;
	else if (current > 0)
		current--;
	else
		return;

	presets[current].Activate(device, false);
}

void KeyOverrideCycle::BackEvent(HackerDeviceDirectMode* device)
{
	if (presets.empty())
		return;

	if (smart)
		UpdateCurrent(device);

	if (current == -1)
		current = (int)presets.size() - 1;
	else if (wrap)
		current = (int)(current ? current : presets.size()) - 1;
	else if (current > 0)
		current--;
	else
		return;

	presets[current].Activate(device, false);
}

void KeyOverrideCycleBack::DownEvent(HackerDevice *device)
{
	return cycle->BackEvent(device);
}
void KeyOverrideCycleBack::DownEvent(HackerDeviceDirectMode* device)
{
	return cycle->BackEvent(device);
}
// In order to change the iniParams, we need to map them back to system memory so that the CPU
// can change the values, then remap them back to the GPU where they can be accessed by shader code.
// This map/unmap code also requires that the texture be created with the D3D11_USAGE_DYNAMIC flag set.
// This map operation can also cause the GPU to stall, so this should be done as rarely as possible.

static void UpdateIniParams(HackerDevice* wrapper)
{
	ID3D11DeviceContext1* realContext = wrapper->GetPassThroughOrigContext1();
	D3D11_MAPPED_SUBRESOURCE mappedResource;

	if (wrapper->mIniTexture) {
		realContext->Map(wrapper->mIniTexture, 0, D3D11_MAP_WRITE_DISCARD, 0, &mappedResource);
		memcpy(mappedResource.pData, G->iniParams.data(), sizeof(DirectX::XMFLOAT4) * G->iniParams.size());
		realContext->Unmap(wrapper->mIniTexture, 0);
		Profiling::iniparams_updates++;
	}
}

std::vector<CommandList*> pending_post_command_lists;
template<class HackerDevice, class HackerContext>
void Override::_Activate(HackerDevice *device, bool override_has_deactivate_condition)
{
	if (is_conditional && condition.evaluate<HackerDevice, HackerContext>(NULL, device) == 0) {
		LogDebug("Skipping override activation: condition not met\n");
		return;
	}

	LogInfo("User key activation -->\n");

	Activating<HackerDevice, HackerContext>(device, override_has_deactivate_condition);
}
template<class HackerDevice, class HackerContext>
void Override::Activating(HackerDevice* device, bool override_has_deactivate_condition)
{
	if (override_has_deactivate_condition) {
		active = true;
		OverrideSave.Save(device, this);
	}

	float sep = FLT_MAX;
	if (mOverrideSeparation)
	{
		sep = mSeparation.evaluate<HackerDevice, HackerContext>(nullptr, device);
		if (sep < 0)
			sep = 0;
		else if (mPersistSeparation)
		{
			if (G->dm_separation_persisted != sep)
			{
				G->dm_separation_persisted = sep;
				G->user_config_dirty |= (int)UserConfigDirty::D3DX;
			}
		}
	}

	float conv = FLT_MAX;
	if (G->dm_auto_convergence == 0)
	{
		if (mOverrideConvergence)
		{
			conv = mConvergence.evaluate<HackerDevice, HackerContext>(nullptr, device);
			if (conv < 0)
				conv = 0;
			else if (mPersistConvergence)
			{
				if (G->dm_convergence_persisted != conv)
				{
					G->dm_convergence_persisted = conv;
					G->user_config_dirty |= (int)UserConfigDirty::D3DX;
				}
			}
		}
	}

	CurrentTransition.ScheduleTransition(device,
		sep,
		conv,
		&mOverrideParams,
		&mOverrideVars,
		transition,
		transition_type);

	RunCommandList(device, device->GetHackerContext(), &activate_command_list, NULL, false);
	if (!override_has_deactivate_condition) {
		// type=activate or type=cycle that don't have an explicit deactivate
		// We run their post lists after the upcoming UpdateTransitions() so
		// that they can see the newly set values
		pending_post_command_lists.emplace_back(&deactivate_command_list);
	}
}
template<class HackerDevice>
void Override::Deactivate(HackerDevice *device)
{
	if (!active) {
		LogInfo("Skipping override deactivation: not active\n");
		return;
	}

	LogInfo("User key deactivation <--\n");

	active = false;
	OverrideSave.Restore(this);

	CurrentTransition.ScheduleTransition(device,
			mUserSeparation,
			mUserConvergence,
			&mSavedParams,
			&mSavedVars,
			release_transition,
			release_transition_type);

	RunCommandList(device, device->GetHackerContext(), &deactivate_command_list, NULL, true);
}
template<class HackerDevice, class HackerContext>
void Override::Toggle(HackerDevice *device)
{
	if (is_conditional && condition.evaluate<HackerDevice, HackerContext>(NULL, device) == 0) {
		LogInfo("Skipping toggle override: condition not met\n");
		return;
	}

	if (active)
		return Deactivate<HackerDevice>(device);
	return Activate(device, true);
}

template<class HackerDevice, class HackerContext>
void Override::Update(HackerDevice* device)
{
	if (is_conditional && condition.evaluate<HackerDevice, HackerContext>(NULL, device) == 0) {
		LogDebug("Skipping override update: condition not met\n");
		return;
	}

	float sep = FLT_MAX;
	if (mOverrideSeparation)
	{
		sep = mSeparation.evaluate<HackerDevice, HackerContext>(nullptr, device);
		if (sep < 0)
			sep = 0;
		else if (mPersistSeparation)
		{
			if (G->dm_separation_persisted != sep)
			{
				G->dm_separation_persisted = sep;
				G->user_config_dirty |= (int)UserConfigDirty::D3DX;
			}
		}
	}

	float conv = FLT_MAX;
	if (G->dm_auto_convergence == 0)
	{
		if (mOverrideConvergence)
		{
			conv = mConvergence.evaluate<HackerDevice, HackerContext>(nullptr, device);
			if (conv < 0)
				conv = 0;
			else if (mPersistConvergence)
			{
				if (G->dm_convergence_persisted != conv)
				{
					G->dm_convergence_persisted = conv;
					G->user_config_dirty |= (int)UserConfigDirty::D3DX;;
				}
			}
		}
	}

	CurrentTransition.ScheduleTransition(device,
		sep,
		conv,
		&mOverrideParams,
		&mOverrideVars,
		transition,
		transition_type);
}

void KeyOverride::DownEvent(HackerDevice *device)
{
	if (type == KeyOverrideType::TOGGLE)
		return Toggle<HackerDevice, HackerContext>(device);

	if (type == KeyOverrideType::HOLD)
		return Activate(device, true);

	return Activate(device, false);
}
void KeyOverride::DownEvent(HackerDeviceDirectMode* device)
{
	if (type == KeyOverrideType::TOGGLE)
		return Toggle<HackerDeviceDirectMode, HackerContextDirectMode>(device);

	if (type == KeyOverrideType::HOLD)
		return Activate(device, true);

	return Activate(device, false);
}

void KeyOverride::UpEvent(HackerDevice *device)
{
	if (type == KeyOverrideType::HOLD)
		return Deactivate<HackerDevice>(device);
}

void KeyOverride::UpEvent(HackerDeviceDirectMode* device)
{
	if (type == KeyOverrideType::HOLD)
		return Deactivate<HackerDeviceDirectMode>(device);
}

void PresetOverride::ParseIniSection(LPCWSTR section)
{
	Override::ParseIniSection(section);
	delay = GetIniInt(section, L"delay", 0, NULL);
}

void PresetOverride::Activate(HackerDevice* device, bool override_has_deactivate_condition)
{
	_Activate<HackerDevice, HackerContext>(device, override_has_deactivate_condition);
}

void PresetOverride::Activate(HackerDeviceDirectMode* device, bool override_has_deactivate_condition)
{
	_Activate<HackerDeviceDirectMode, HackerContextDirectMode>(device, override_has_deactivate_condition);
}

void PresetOverride::Trigger(CommandListCommand *triggered_from)
{
	if (unique_triggers_required) {
		triggers_this_frame.insert(triggered_from);
		if (triggers_this_frame.size() >= unique_triggers_required)
			triggered = true;
	} else {
		triggered = true;
	}
}

void PresetOverride::Exclude()
{
	excluded = true;
}

template<class HackerDevice, class HackerContext>
void PresetOverride::_Activate(HackerDevice* device, bool override_has_deactivate_condition)
{
	if (is_conditional && condition.evaluate<HackerDevice, HackerContext>(NULL, device) == 0) {
		LogDebug("Skipping override activation: condition not met\n");
		return;
	}

	LogInfo("User key activation -->\n");

	if (delay > 0 && !delayed) {
		ULONGLONG now = GetTickCount64();
		delayed = true;
		delayed_time = now;
		return;
	}

	Activating<HackerDevice, HackerContext>(device, override_has_deactivate_condition);
}

// Called on present to update the activation status. If the preset was
// triggered this frame it will remain active, otherwise it will deactivate.
template<class HackerDevice, class HackerContext>
void PresetOverride::Update(HackerDevice *wrapper)
{
	bool delay_finished = false;
	if (delayed)
	{
		ULONGLONG now = GetTickCount64();
		if ((now - delayed_time) >= delay)
			delay_finished = true;
		else
			goto end;
	}

	if (!active && triggered && !excluded)
		Activate(wrapper, true);
	else if (active && (!triggered || excluded))
		Override::Deactivate<HackerDevice>(wrapper);
	else if (active && !MatchesCurrent(wrapper))
		Override::Update<HackerDevice, HackerContext>(wrapper);

end:
	if (delay_finished)
	{
		delayed = false;
		delayed_time = 0;
	}
	if (unique_triggers_required)
		triggers_this_frame.clear();
	triggered = false;
	excluded = false;
}

static void _ScheduleTransition(struct OverrideTransitionParam *transition,
		char *name, float current, float val, ULONGLONG now, int time,
		TransitionType transition_type)
{
	LogInfoNoNL(" %s: %#.2g -> %#.2g", name, current, val);
	transition->start = current;
	transition->target = val;
	transition->activation_time = now;
	transition->time = time;
	transition->transition_type = transition_type;
}
// FIXME: Clean up the wide vs sensible string mess and remove this duplicate function:
static void _ScheduleTransition(struct OverrideTransitionParam *transition,
		const wchar_t *name, float current, float val, ULONGLONG now, int time,
		TransitionType transition_type)
{
	LogInfoNoNL(" %S: %#.2g -> %#.2g", name, current, val);
	transition->start = current;
	transition->target = val;
	transition->activation_time = now;
	transition->time = time;
	transition->transition_type = transition_type;
}

void OverrideTransition::ScheduleTransition(HackerDevice *wrapper,
		float target_separation, float target_convergence,
		OverrideParams *targets,
		OverrideVars *var_targets,
		int time, TransitionType transition_type)
{
	ULONGLONG now = GetTickCount64();
	NvAPI_Status err;
	float current;
	char buf[8];
	OverrideParams::iterator i;
	OverrideVars::iterator j;

	LogInfoNoNL(" Override");
	if (time) {
		LogInfoNoNL(" transition: %ims", time);
		LogInfoNoNL(" transition_type: %s",
			lookup_enum_name<const char *, TransitionType>(TransitionTypeNames, transition_type));
	}

	if (target_separation != FLT_MAX) {
		err = Profiling::NvAPI_Stereo_GetSeparation(wrapper->mStereoHandle, &current);
		if (err != NVAPI_OK)
			LogDebug("    Stereo_GetSeparation failed: %i\n", err);
		_ScheduleTransition(&separation, "separation", current, target_separation, now, time, transition_type);
	}
	if (target_convergence != FLT_MAX) {
		err = Profiling::NvAPI_Stereo_GetConvergence(wrapper->mStereoHandle, &current);
		if (err != NVAPI_OK)
			LogDebug("    Stereo_GetConvergence failed: %i\n", err);
		_ScheduleTransition(&convergence, "convergence", current, target_convergence, now, time, transition_type);
	}
	for (i = targets->begin(); i != targets->end(); i++) {
		StringCchPrintfA(buf, 8, "%c%.0i", i->first.chr(), i->first.idx);
		_ScheduleTransition(&params[i->first], buf, G->iniParams[i->first.idx].*i->first.component,
				i->second.evaluate<HackerDevice, HackerContext>(nullptr, wrapper), now, time, transition_type);
	}
	for (j = var_targets->begin(); j != var_targets->end(); j++) {
		_ScheduleTransition(&vars[j->first], j->first->name.c_str(), *(j->first->get_pval()),
				j->second.evaluate<HackerDevice, HackerContext>(nullptr, wrapper), now, time, transition_type);
	}
	LogInfo("\n");
}
void OverrideTransition::ScheduleTransition(HackerDeviceDirectMode* wrapper,
	float target_separation, float target_convergence,
	OverrideParams* targets,
	OverrideVars* var_targets,
	int time, TransitionType transition_type)
{
	ULONGLONG now = GetTickCount64();
	float current;
	char buf[8];
	OverrideParams::iterator i;
	OverrideVars::iterator j;

	LogInfoNoNL(" Override");
	if (time) {
		LogInfoNoNL(" transition: %ims", time);
		LogInfoNoNL(" transition_type: %s",
			lookup_enum_name<const char*, TransitionType>(TransitionTypeNames, transition_type));
	}

	if (target_separation != FLT_MAX) {
		current = G->dm_separation;
		_ScheduleTransition(&separation, "separation", current, target_separation, now, time, transition_type);
	}
	if (target_convergence != FLT_MAX) {
		current = G->dm_convergence;
		_ScheduleTransition(&convergence, "convergence", current, target_convergence, now, time, transition_type);
	}
	for (i = targets->begin(); i != targets->end(); i++) {
		StringCchPrintfA(buf, 8, "%c%.0i", i->first.chr(), i->first.idx);
		_ScheduleTransition(&params[i->first], buf, G->iniParams[i->first.idx].*i->first.component,
			i->second.evaluate<HackerDeviceDirectMode, HackerContextDirectMode>(nullptr, wrapper), now, time, transition_type);
	}
	for (j = var_targets->begin(); j != var_targets->end(); j++) {
		_ScheduleTransition(&vars[j->first], j->first->name.c_str(), *(j->first->get_pval()),
			j->second.evaluate<HackerDeviceDirectMode, HackerContextDirectMode>(nullptr, wrapper), now, time, transition_type);
	}
	LogInfo("\n");
}
void OverrideTransition::ScheduleTransition(HackerDevice *wrapper,
		float target_separation, float target_convergence,
		std::map<OverrideParam, float> *targets,
		std::map<Variable*, float> *var_targets,
		int time, TransitionType transition_type)
{
	ULONGLONG now = GetTickCount64();
	NvAPI_Status err;
	float current;
	char buf[8];
	std::map<OverrideParam, float>::iterator i;
	std::map<Variable*, float>::iterator j;

	LogInfoNoNL(" Override");
	if (time) {
		LogInfoNoNL(" transition: %ims", time);
		LogInfoNoNL(" transition_type: %s",
			lookup_enum_name<const char *, TransitionType>(TransitionTypeNames, transition_type));
	}

	if (target_separation != FLT_MAX) {
		err = Profiling::NvAPI_Stereo_GetSeparation(wrapper->mStereoHandle, &current);
		if (err != NVAPI_OK)
			LogDebug("    Stereo_GetSeparation failed: %i\n", err);
		_ScheduleTransition(&separation, "separation", current, target_separation, now, time, transition_type);
	}
	if (target_convergence != FLT_MAX) {
		err = Profiling::NvAPI_Stereo_GetConvergence(wrapper->mStereoHandle, &current);
		if (err != NVAPI_OK)
			LogDebug("    Stereo_GetConvergence failed: %i\n", err);
		_ScheduleTransition(&convergence, "convergence", current, target_convergence, now, time, transition_type);
	}
	for (i = targets->begin(); i != targets->end(); i++) {
		StringCchPrintfA(buf, 8, "%c%.0i", i->first.chr(), i->first.idx);
		_ScheduleTransition(&params[i->first], buf, G->iniParams[i->first.idx].*i->first.component,
				i->second, now, time, transition_type);
	}
	for (j = var_targets->begin(); j != var_targets->end(); j++) {
		_ScheduleTransition(&vars[j->first], j->first->name.c_str(), *(j->first->get_pval()),
				j->second, now, time, transition_type);
	}
	LogInfo("\n");
}
void OverrideTransition::ScheduleTransition(HackerDeviceDirectMode* wrapper,
	float target_separation, float target_convergence,
	std::map<OverrideParam, float>* targets,
	std::map<Variable*, float>* var_targets,
	int time, TransitionType transition_type)
{
	ULONGLONG now = GetTickCount64();
	float current;
	char buf[8];
	std::map<OverrideParam, float>::iterator i;
	std::map<Variable*, float>::iterator j;

	LogInfoNoNL(" Override");
	if (time) {
		LogInfoNoNL(" transition: %ims", time);
		LogInfoNoNL(" transition_type: %s",
			lookup_enum_name<const char*, TransitionType>(TransitionTypeNames, transition_type));
	}

	if (target_separation != FLT_MAX) {
		current = G->dm_separation;
		_ScheduleTransition(&separation, "separation", current, target_separation, now, time, transition_type);
	}
	if (target_convergence != FLT_MAX) {
		current = G->dm_convergence;
		_ScheduleTransition(&convergence, "convergence", current, target_convergence, now, time, transition_type);
	}
	for (i = targets->begin(); i != targets->end(); i++) {
		StringCchPrintfA(buf, 8, "%c%.0i", i->first.chr(), i->first.idx);
		_ScheduleTransition(&params[i->first], buf, G->iniParams[i->first.idx].*i->first.component,
			i->second, now, time, transition_type);
	}
	for (j = var_targets->begin(); j != var_targets->end(); j++) {
		_ScheduleTransition(&vars[j->first], j->first->name.c_str(), *(j->first->get_pval()),
			j->second, now, time, transition_type);
	}
	LogInfo("\n");
}
void OverrideTransition::UpdatePresets(HackerDevice *wrapper)
{
	PresetOverrideMap::iterator i;

	// Deactivate any presets that were not triggered this frame:
	for (i = presetOverrides.begin(); i != presetOverrides.end(); i++)
		i->second.Update<HackerDevice, HackerContext>(wrapper);
}
void OverrideTransition::UpdatePresets(HackerDeviceDirectMode* wrapper)
{
	PresetOverrideMap::iterator i;

	// Deactivate any presets that were not triggered this frame:
	for (i = presetOverrides.begin(); i != presetOverrides.end(); i++)
		i->second.Update<HackerDeviceDirectMode, HackerContextDirectMode>(wrapper);
}

static float _UpdateTransition(struct OverrideTransitionParam *transition, ULONGLONG now)
{
	ULONGLONG time;
	float percent;

	if (transition->time == -1)
		return FLT_MAX;

	if (transition->time == 0) {
		transition->time = -1;
		return transition->target;
	}

	time = now - transition->activation_time;
	percent = (float)time / transition->time;

	if (percent >= 1.0f) {
		transition->time = -1;
		return transition->target;
	}

	if (transition->transition_type == TransitionType::COSINE)
		percent = (float)((1.0 - cos(percent * M_PI)) / 2.0);

	percent = transition->target * percent + transition->start * (1.0f - percent);

	return percent;
}
void OverrideTransition::UpdateTransitions(HackerDeviceDirectMode* wrapper)
{
	std::map<OverrideParam, OverrideTransitionParam>::iterator i;
	std::map<Variable*, OverrideTransitionParam>::iterator j;
	ULONGLONG now = GetTickCount64();
	float val;

	val = _UpdateTransition(&separation, now);
	if (val != FLT_MAX) {
		LogInfo(" Transitioning separation to %#.2f\n", val);
		//if (G->gDirectMode == DirectMode::Spatial_Labs) {
		//	G->separation_step = (val / G->osd_depth_base);
		//	G->dm_actual_separation = val + ((G->osd_depth - G->osd_depth_base) * G->separation_step);
		//}
		//else
		if (G->allow_sep_changes > 1 && val >= 0)
		{
			G->dm_actual_separation = val;
			G->dm_separation = val;
		}
	}

	val = _UpdateTransition(&convergence, now);
	if (val != FLT_MAX) {
		LogInfo(" Transitioning convergence to %#.2f\n", val);
		if (val > 0)
		{
			if (G->gDirectMode == DirectMode::Spatial_Labs) {
				float delta = (G->osd_popout - G->osd_popout_base);
				G->dm_actual_convergence = val * (delta == 0.0f ? 1.0f : (pow((delta > 0 ? G->popout_conv_step_up_multi : G->popout_conv_step_down_multi), abs(delta))));
			}
			else
				G->dm_actual_convergence = val;
			G->dm_convergence = val;
		}
	}

	if (!params.empty()) {
		LogDebugNoNL(" IniParams remapped to ");
		for (i = params.begin(); i != params.end();) {
			float val = _UpdateTransition(&i->second, now);
			G->iniParams[i->first.idx].*i->first.component = val;
			LogDebugNoNL("%c%.0i=%#.2g, ", i->first.chr(), i->first.idx, val);
			if (i->second.time == -1)
				i = params.erase(i);
			else
				i++;
		}
		LogDebug("\n");

		UpdateIniParams(wrapper);
	}

	if (!vars.empty()) {
		LogDebugNoNL(" Variables remapped to ");
		for (j = vars.begin(); j != vars.end();) {
			float val = _UpdateTransition(&j->second, now);
			if (*(j->first->get_pval()) != val) {
				j->first->set_fval(val);
				if (j->first->flags & VariableFlags::PERSIST)
					G->user_config_dirty |= (int)UserConfigDirty::D3DX;
			}
			LogDebugNoNL("%S=%#.2g, ", j->first->name.c_str(), val);
			if (j->second.time == -1)
				j = vars.erase(j);
			else
				j++;
		}
		LogDebug("\n");
	}

	// Run any post command lists from type=activate / cycle now so that
	// they can see the first frame of the updated value:
	for (auto i : pending_post_command_lists)
		RunCommandList(wrapper, wrapper->GetHackerContext(), i, NULL, true);
	pending_post_command_lists.clear();
}
void OverrideTransition::UpdateTransitions(HackerDevice *wrapper)
{
	std::map<OverrideParam, OverrideTransitionParam>::iterator i;
	std::map<Variable*, OverrideTransitionParam>::iterator j;
	ULONGLONG now = GetTickCount64();
	NvAPI_Status err;
	float val;

	val = _UpdateTransition(&separation, now);
	if (val != FLT_MAX) {
		LogInfo(" Transitioning separation to %#.2f\n", val);

		NvAPIOverride();
		err = Profiling::NvAPI_Stereo_SetSeparation(wrapper->mStereoHandle, val);
		if (err != NVAPI_OK)
			LogDebug("    Stereo_SetSeparation failed: %i\n", err);
	}

	val = _UpdateTransition(&convergence, now);
	if (val != FLT_MAX) {
		LogInfo(" Transitioning convergence to %#.2f\n", val);

		NvAPIOverride();
		err = Profiling::NvAPI_Stereo_SetConvergence(wrapper->mStereoHandle, val);
		if (err != NVAPI_OK)
			LogDebug("    Stereo_SetConvergence failed: %i\n", err);
	}

	if (!params.empty()) {
		LogDebugNoNL(" IniParams remapped to ");
		for (i = params.begin(); i != params.end();) {
			float val = _UpdateTransition(&i->second, now);
			G->iniParams[i->first.idx].*i->first.component = val;
			LogDebugNoNL("%c%.0i=%#.2g, ", i->first.chr(), i->first.idx, val);
			if (i->second.time == -1)
				i = params.erase(i);
			else
				i++;
		}
		LogDebug("\n");

		UpdateIniParams(wrapper);
	}

	if (!vars.empty()) {
		LogDebugNoNL(" Variables remapped to ");
		for (j = vars.begin(); j != vars.end();) {
			float val = _UpdateTransition(&j->second, now);
			if (*(j->first->get_pval()) != val) {
				j->first->set_fval(val);
				if (j->first->flags & VariableFlags::PERSIST)
					G->user_config_dirty |= (int)UserConfigDirty::D3DX;
			}
			LogDebugNoNL("%S=%#.2g, ", j->first->name.c_str(), val);
			if (j->second.time == -1)
				j = vars.erase(j);
			else
				j++;
		}
		LogDebug("\n");
	}

	// Run any post command lists from type=activate / cycle now so that
	// they can see the first frame of the updated value:
	for (auto i : pending_post_command_lists)
		RunCommandList(wrapper, wrapper->GetHackerContext(), i, NULL, true);
	pending_post_command_lists.clear();
}

void OverrideTransition::Stop()
{
	params.clear();
	vars.clear();
	separation.time = -1;
	convergence.time = -1;
}

OverrideGlobalSaveParam::OverrideGlobalSaveParam() :
	save(FLT_MAX),
	refcount(0)
{
}

float OverrideGlobalSaveParam::Reset()
{
	float ret = save;

	save = FLT_MAX;
	refcount = 0;

	return ret;
}

void OverrideGlobalSave::Reset(HackerDevice* wrapper)
{
	NvAPI_Status err;
	float val;

	params.clear();
	vars.clear();

	// Restore any saved separation & convergence settings to prevent a
	// currently active preset from becoming the default on config reload.
	//
	// If there is no active preset, but there is a transition in progress,
	// use it's target to avoid an intermediate value becoming the default.
	//
	// Don't worry about the ini params since the config reload will reset
	// them anyway.
	val = separation.Reset();
	if (val == FLT_MAX && CurrentTransition.separation.time != -1)
		val = CurrentTransition.separation.target;
	if (val != FLT_MAX) {
		LogInfo(" Restoring separation to %#.2f\n", val);

		NvAPIOverride();
		err = Profiling::NvAPI_Stereo_SetSeparation(wrapper->mStereoHandle, val);
		if (err != NVAPI_OK)
			LogDebug("    Stereo_SetSeparation failed: %i\n", err);
	}

	val = convergence.Reset();
	if (val == FLT_MAX && CurrentTransition.convergence.time != -1)
		val = CurrentTransition.convergence.target;
	if (val != FLT_MAX) {
		LogInfo(" Restoring convergence to %#.2f\n", val);

		NvAPIOverride();
		err = Profiling::NvAPI_Stereo_SetConvergence(wrapper->mStereoHandle, val);
		if (err != NVAPI_OK)
			LogDebug("    Stereo_SetConvergence failed: %i\n", err);
	}

	// Make sure any current transition won't continue to change the
	// parameters after the reset:
	CurrentTransition.Stop();
}
void OverrideGlobalSave::Reset(HackerDeviceDirectMode* wrapper)
{
	float val;

	params.clear();
	vars.clear();

	// Restore any saved separation & convergence settings to prevent a
	// currently active preset from becoming the default on config reload.
	//
	// If there is no active preset, but there is a transition in progress,
	// use it's target to avoid an intermediate value becoming the default.
	//
	// Don't worry about the ini params since the config reload will reset
	// them anyway.
	val = separation.Reset();
	if (val == FLT_MAX && CurrentTransition.separation.time != -1)
		val = CurrentTransition.separation.target;
	if (val != FLT_MAX) {
		LogInfo(" Restoring separation to %#.2f\n", val);
		/*if (G->gDirectMode == DirectMode::Spatial_Labs) {
			G->separation_step = (val / G->osd_depth_base);
			G->dm_actual_separation = val + ((G->osd_depth - G->osd_depth_base) * G->separation_step);
		}
		else*/
		if (G->allow_sep_changes > 1 && val >= 0)
		{
			G->dm_actual_separation = val;
			G->dm_separation = val;
		}
	}

	val = convergence.Reset();
	if (val == FLT_MAX && CurrentTransition.convergence.time != -1)
		val = CurrentTransition.convergence.target;
	if (val != FLT_MAX) {
		LogInfo(" Restoring convergence to %#.2f\n", val);
		if (val > 0)
		{
			if (G->gDirectMode == DirectMode::Spatial_Labs) {
				float delta = (G->osd_popout - G->osd_popout_base);
				G->dm_actual_convergence = val * (delta == 0.0f ? 1.0f : (pow((delta > 0 ? G->popout_conv_step_up_multi : G->popout_conv_step_down_multi), abs(delta))));
			}
			else
				G->dm_actual_convergence = val;
			G->dm_convergence = val;
		}
	}

	// Make sure any current transition won't continue to change the
	// parameters after the reset:
	CurrentTransition.Stop();
}
void OverrideGlobalSaveParam::Save(float val)
{
	if (!refcount)
		save = val;
	refcount++;
}

// Saves the current values for each parameter to the override's local save
// area, and the global save area (if nothing is already saved there).
// If a parameter is currently in a transition, the target value of that
// transition is used instead of the current value. This prevents an
// intermediate transition value from being saved and restored later (e.g. if
// rapidly pressing RMB with a release_transition set).
void OverrideGlobalSave::Save(HackerDeviceDirectMode* wrapper, Override* preset)
{
	OverrideParams::iterator i;
	OverrideVars::iterator j;
	float val;

	if (preset->mOverrideSeparation) {
		if (CurrentTransition.separation.time != -1) {
			val = CurrentTransition.separation.target;
		}
		else
			val = G->dm_separation;

		preset->mUserSeparation = val;
		separation.Save(val);
	}

	if (preset->mOverrideConvergence) {
		if (CurrentTransition.convergence.time != -1) {
			val = CurrentTransition.convergence.target;
		}
		else
			val = G->dm_convergence;

		preset->mUserConvergence = val;
		convergence.Save(val);
	}

	for (i = preset->mOverrideParams.begin(); i != preset->mOverrideParams.end(); i++) {
		std::map<OverrideParam, OverrideTransitionParam>::iterator transition = CurrentTransition.params.find(i->first);
		if (transition != CurrentTransition.params.end() && transition->second.time != -1)
			val = transition->second.target;
		else
			val = G->iniParams[i->first.idx].*i->first.component;

		preset->mSavedParams[i->first] = val;
		params[i->first].Save(val);
	}

	for (j = preset->mOverrideVars.begin(); j != preset->mOverrideVars.end(); j++) {
		std::map<Variable*, OverrideTransitionParam>::iterator transition = CurrentTransition.vars.find(j->first);
		if (transition != CurrentTransition.vars.end() && transition->second.time != -1)
			val = transition->second.target;
		else
			val = *(j->first->get_pval());

		preset->mSavedVars[j->first] = val;
		vars[j->first].Save(val);
	}
}
void OverrideGlobalSave::Save(HackerDevice *wrapper, Override *preset)
{
	OverrideParams::iterator i;
	OverrideVars::iterator j;
	NvAPI_Status err;
	float val;

	if (preset->mOverrideSeparation) {
		if (CurrentTransition.separation.time != -1) {
			val = CurrentTransition.separation.target;
		} else {
			err = Profiling::NvAPI_Stereo_GetSeparation(wrapper->mStereoHandle, &val);
			if (err != NVAPI_OK) {
				LogDebug("    Stereo_GetSeparation failed: %i\n", err);
			}
		}

		preset->mUserSeparation = val;
		separation.Save(val);
	}

	if (preset->mOverrideConvergence) {
		if (CurrentTransition.convergence.time != -1) {
			val = CurrentTransition.convergence.target;
		} else {
			err = Profiling::NvAPI_Stereo_GetConvergence(wrapper->mStereoHandle, &val);
			if (err != NVAPI_OK) {
				LogDebug("    Stereo_GetConvergence failed: %i\n", err);
			}
		}

		preset->mUserConvergence = val;
		convergence.Save(val);
	}

	for (i = preset->mOverrideParams.begin(); i != preset->mOverrideParams.end(); i++) {
		std::map<OverrideParam, OverrideTransitionParam>::iterator transition = CurrentTransition.params.find(i->first);
		if (transition != CurrentTransition.params.end() && transition->second.time != -1)
			val = transition->second.target;
		else
			val = G->iniParams[i->first.idx].*i->first.component;

		preset->mSavedParams[i->first] = val;
		params[i->first].Save(val);
	}

	for (j = preset->mOverrideVars.begin(); j != preset->mOverrideVars.end(); j++) {
		std::map<Variable*, OverrideTransitionParam>::iterator transition = CurrentTransition.vars.find(j->first);
		if (transition != CurrentTransition.vars.end() && transition->second.time != -1)
			val = transition->second.target;
		else
			val = *(j->first->get_pval());

		preset->mSavedVars[j->first] = val;
		vars[j->first].Save(val);
	}
}

int OverrideGlobalSaveParam::Restore(float *val)
{
	refcount--;

	if (!refcount) {
		if (val)
			*val = save;
		save = FLT_MAX;
	} else if (refcount < 0) {
		LogInfo("BUG! OverrideGlobalSaveParam refcount < 0!\n");
	}

	return refcount;
}

void OverrideGlobalSave::Restore(Override *preset)
{
	OverrideParams::iterator j;
	OverrideVars::iterator l;

	// This replaces the local saved values in the override with the global
	// ones for any parameters where this is the last override being
	// deactivated. This ensures that we will finally restore the original
	// value, even if keys were held and released in a bad order, or a
	// local value was saved in the middle of a transition.

	if (preset->mOverrideSeparation)
		separation.Restore(&preset->mUserSeparation);
	if (preset->mOverrideConvergence)
		convergence.Restore(&preset->mUserConvergence);

	for (auto next = begin(params), i = next; i != end(params); i = next) {
		next++;
		j = preset->mOverrideParams.find(i->first);
		if (j != preset->mOverrideParams.end()) {
			if (!i->second.Restore(&preset->mSavedParams[i->first])) {
				LogDebug("removed ini param %c%.0i save area\n", i->first.chr(), i->first.idx);
				next = params.erase(i);
			}
		}
	}

	for (auto next = begin(vars), k = next; k != end(vars); k = next) {
		next++;
		l = preset->mOverrideVars.find(k->first);
		if (l != preset->mOverrideVars.end()) {
			if (!k->second.Restore(&preset->mSavedVars[k->first])) {
				LogDebug("removed var %S save area\n", k->first->name.c_str());
				next = vars.erase(k);
			}
		}
	}
}
