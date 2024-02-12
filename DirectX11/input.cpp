#include "Input.h"

#include <Xinput.h>
#include <vector>
#include <algorithm>
#include <sstream>

#include "log.h"
#include "util.h"
#include "vkeys.h"
#include "IniHandler.h"
#include "HackerDXGI.h"
#include <codecvt>
#include <locale>
// Set a function pointer to the xinput get state call. By default, set it to
// XInputGetState() in whichever xinput we are linked to (xinput9_1_0.dll). If
// the d3dx.ini is using the guide button we will try to switch to either
// xinput 1.3 or 1.4 to get access to the undocumented XInputGetStateEx() call.
// We can't rely on these existing on Win7 though, so if we fail to load them
// don't treat it as fatal and continue using the original one.
static HMODULE xinput_lib;
typedef DWORD (WINAPI *tXInputGetState)(DWORD dwUserIndex, XINPUT_STATE* pState);
static tXInputGetState _XInputGetState = XInputGetState;

static void SwitchToXinpuGetStateEx()
{
	tXInputGetState XInputGetStateEx;

	if (xinput_lib)
		return;

	// 3DMigoto is linked against xinput9_1_0.dll, but that version does
	// not export XInputGetStateEx to get the guide button. Try loading
	// xinput 1.3 and 1.4, which both support this functionality.
	xinput_lib = LoadLibrary(L"xinput1_3.dll");
	if (xinput_lib) {
		LogInfo("Loaded xinput1_3.dll for guide button support\n");
	} else {
		xinput_lib = LoadLibrary(L"xinput1_4.dll");
		if (xinput_lib) {
			LogInfo("Loaded xinput1_4.dll for guide button support\n");
		} else {
			LogInfo("ERROR: Unable to load xinput 1.3 or 1.4: Guide button will not be available\n");
			return;
		}
	}

	// Unnamed and undocumented exports FTW
	LPCSTR XInputGetStateExOrdinal = (LPCSTR)100;
	XInputGetStateEx = (tXInputGetState)GetProcAddress(xinput_lib, XInputGetStateExOrdinal);
	if (!XInputGetStateEx) {
		LogInfo("ERROR: Unable to get XInputGetStateEx: Guide button will not be available\n");
		return;
	}

	_XInputGetState = XInputGetStateEx;
}

// VS2013 BUG WORKAROUND: Make sure this class has a unique type name!
class KeyParseError: public exception {} keyParseError;

void InputListener::UpEvent(HackerDevice *device)
{
}

void InputListener::UpEvent(HackerDeviceDirectMode* device)
{
}

// -----------------------------------------------------------------------------
template<class Device>
InputCallbacks<Device>::InputCallbacks<Device>(InputCallback<Device> down_cb, InputCallback<Device> up_cb,
		void *private_data) :
	down_cb(down_cb),
	up_cb(up_cb),
	private_data(private_data)
{}
void InputCallbacks<HackerDevice>::DownEvent(HackerDevice *device)
{
	if (down_cb)
		return down_cb(device, private_data);
}

void InputCallbacks<HackerDevice>::UpEvent(HackerDevice *device)
{
	if (up_cb)
		return up_cb(device, private_data);
}
void InputCallbacks<HackerDevice>::DownEvent(HackerDeviceDirectMode* device)
{
	if (down_cb)
		return down_cb(device, private_data);
}

void InputCallbacks<HackerDevice>::UpEvent(HackerDeviceDirectMode* device)
{
	if (up_cb)
		return up_cb(device, private_data);
}
void InputCallbacks<HackerDeviceDirectMode>::DownEvent(HackerDevice* device)
{
	//if (down_cb)
	//	return down_cb(device, private_data);
}

void InputCallbacks<HackerDeviceDirectMode>::UpEvent(HackerDevice* device)
{
	//if (up_cb)
	//	return up_cb(device, private_data);
}
void InputCallbacks<HackerDeviceDirectMode>::DownEvent(HackerDeviceDirectMode* device)
{
	if (down_cb)
		return down_cb(device, private_data);
}

void InputCallbacks<HackerDeviceDirectMode>::UpEvent(HackerDeviceDirectMode* device)
{
	if (up_cb)
		return up_cb(device, private_data);
}
// -----------------------------------------------------------------------------

InputAction::InputAction(InputButton *button, shared_ptr<InputListener> listener) :
		last_state(false),
		button(button),
		listener(listener)
	{}

InputAction::~InputAction()
{
	delete button;
}

bool InputAction::Dispatch(HackerDevice *device)
{
	bool state = button->CheckState();

	if (state == last_state)
		return false;

	if (state)
		listener->DownEvent(device);
	else
		listener->UpEvent(device);

	last_state = state;

	return true;
}

bool InputAction::Dispatch(HackerDeviceDirectMode* device)
{
	bool state = button->CheckState();

	if (state == last_state)
		return false;

	if (state)
		listener->DownEvent(device);
	else
		listener->UpEvent(device);

	last_state = state;

	return true;
}


// -----------------------------------------------------------------------------

VKInputButton::VKInputButton(const wchar_t *keyName) :
	invert(false)
{
	if (!_wcsnicmp(keyName, L"no_", 3)) {
		invert = true;
		keyName += 3;
	}

	vkey = ParseVKey(keyName);
	if (vkey < 0)
		throw keyParseError;
}

// The check for < 0 is a little odd.  The reason to use this form is because
// the call can also set the low bit in different situations that can theoretically
// result in non-zero, but top bit not set. This form ensures we only test the
// actual key bit.

bool VKInputButton::CheckState()
{
	return ((real_GetAsyncKeyState(vkey) < 0) ^ invert);
}


// -----------------------------------------------------------------------------
// The RepeatAction is to allow for auto-repeat on hunting operations.
// Regular user inputs, and not all hunting operations are suitable for auto-
// repeat.  These are only created for operations that desire auto-repeat,
// otherwise the VKInputButton or XInputButton is used.

// For Dispatch, we have no need to be called as often as we are, that's just
// an artifact of where we get processing time, from the Draw() calls made by the game.
// To trim this down to a sensible human-oriented, keyboard input type time, we'll
// use the GetTickCount64 to skip processing.  The reason to add this limiter is
// to make auto-repeat slow enough to be usable, and consistent.

// TODO: Determine if an alternate thread can properly provide time. That would make
// it possible to simply have the OS call us as desired.

RepeatingInputAction::RepeatingInputAction(InputButton *button, shared_ptr<InputListener> listener, int repeat) :
	repeatRate(repeat),
	InputAction(button, listener)
{}

bool RepeatingInputAction::Dispatch(HackerDevice *device)
{
	int ms = (1000 / repeatRate);
	if (GetTickCount64() < (lastTick + ms))
		return false;

	bool state = button->CheckState();

	// Only allow auto-repeat for down events.
	if (state || (state != last_state))
	{
		if (state)
			listener->DownEvent(device);
		else
			listener->UpEvent(device);

		lastTick = GetTickCount64();
		last_state = state;

		return true;
	}

	return false;
}

bool RepeatingInputAction::Dispatch(HackerDeviceDirectMode* device)
{
	int ms = (1000 / repeatRate);
	if (GetTickCount64() < (lastTick + ms))
		return false;

	bool state = button->CheckState();

	// Only allow auto-repeat for down events.
	if (state || (state != last_state))
	{
		if (state)
			listener->DownEvent(device);
		else
			listener->UpEvent(device);

		lastTick = GetTickCount64();
		last_state = state;

		return true;
	}

	return false;
}

DelayedInputAction::DelayedInputAction(InputButton *button, shared_ptr<InputListener> listener, int delay_down, int delay_up) :
	delay_down(delay_down),
	delay_up(delay_up),
	effective_state(false),
	state_change_time(0),
	InputAction(button, listener)
{}

bool DelayedInputAction::Dispatch(HackerDevice *device)
{
	ULONGLONG now = GetTickCount64();
	bool state = button->CheckState();

	if (state != last_state)
		state_change_time = now;
	last_state = state;

	if (state != effective_state) {
		if (state && ((now - state_change_time) >= delay_down)) {
			effective_state = state;
			listener->DownEvent(device);
			return true;
		} else if (!state && ((now - state_change_time) >= delay_up)) {
			effective_state = state;
			listener->UpEvent(device);
			return true;
		}
	}

	return false;
}

bool DelayedInputAction::Dispatch(HackerDeviceDirectMode* device)
{
	ULONGLONG now = GetTickCount64();
	bool state = button->CheckState();

	if (state != last_state)
		state_change_time = now;
	last_state = state;

	if (state != effective_state) {
		if (state && ((now - state_change_time) >= delay_down)) {
			effective_state = state;
			listener->DownEvent(device);
			return true;
		}
		else if (!state && ((now - state_change_time) >= delay_up)) {
			effective_state = state;
			listener->UpEvent(device);
			return true;
		}
	}

	return false;
}

// -----------------------------------------------------------------------------

struct XInputState_t {
	XINPUT_STATE state;
	bool connected;
};
static XInputState_t XInputState[4];

bool XInputButton::_CheckState(int controller)
{
	XINPUT_GAMEPAD *gamepad = &XInputState[controller].state.Gamepad;

	if (!XInputState[controller].connected)
		return false; // Don't invert if it's not connected

	if (button && (gamepad->wButtons & button))
		return true ^ invert;
	if (left_trigger && (gamepad->bLeftTrigger >= left_trigger))
		return true ^ invert;
	if (right_trigger && (gamepad->bRightTrigger >= right_trigger))
		return true ^ invert;

	return false ^ invert;
}

static EnumName_t<wchar_t *, WORD> XInputButtons[] = {
	{L"DPAD_UP", XINPUT_GAMEPAD_DPAD_UP},
	{L"DPAD_DOWN", XINPUT_GAMEPAD_DPAD_DOWN},
	{L"DPAD_LEFT", XINPUT_GAMEPAD_DPAD_LEFT},
	{L"DPAD_RIGHT", XINPUT_GAMEPAD_DPAD_RIGHT},
	{L"START", XINPUT_GAMEPAD_START},
	{L"BACK", XINPUT_GAMEPAD_BACK},
	{L"LEFT_THUMB", XINPUT_GAMEPAD_LEFT_THUMB},
	{L"RIGHT_THUMB", XINPUT_GAMEPAD_RIGHT_THUMB},
	{L"LEFT_SHOULDER", XINPUT_GAMEPAD_LEFT_SHOULDER},
	{L"RIGHT_SHOULDER", XINPUT_GAMEPAD_RIGHT_SHOULDER},
	{L"A", XINPUT_GAMEPAD_A},
	{L"B", XINPUT_GAMEPAD_B},
	{L"X", XINPUT_GAMEPAD_X},
	{L"Y", XINPUT_GAMEPAD_Y},
	{L"GUIDE", 0x400}, /* Requires undocumented XInputGetStateEx call in xinput 1.3 / 1.4 */
};

// This function is parsing strings with formats such as:
//
// XB_DPAD_DOWN           - dpad down on any controller
// xb1_left_trigger > 128 - left trigger half way on 1st controller
//
// I originally wrote this using regular expressions rather than C style
// pointer arithmetic, but it looks like MSVC's implementation may be buggy
// (either that or I have a very precise 100% reproducable memory corruption
// issue), which isn't that surprising given that regular expressions are
// uncommon in the Windows world. Feel free to rewrite this in a cleaner way.
XInputButton::XInputButton(const wchar_t *keyName) :
	controller(-1),
	button(0),
	left_trigger(0),
	right_trigger(0),
	invert(false)
{
	int i, threshold = XINPUT_GAMEPAD_TRIGGER_THRESHOLD;
	::byte *trigger;

	if (!_wcsnicmp(keyName, L"no_", 3)) {
		invert = true;
		keyName += 3;
	}

	if (_wcsnicmp(keyName, L"XB", 2))
		throw keyParseError;
	keyName += 2;

	if (*keyName >= L'1' && *keyName <= L'4') {
		controller = *keyName - L'1';
		keyName++;
	}

	if (*keyName != L'_')
		throw keyParseError;
	keyName++;

	for (i = 0; i < ARRAYSIZE(XInputButtons); i++) {
		if (!_wcsicmp(keyName, XInputButtons[i].name)) {
			button = XInputButtons[i].val;
			break;
		}
	}

	if (!_wcsicmp(keyName, L"GUIDE"))
		SwitchToXinpuGetStateEx();

	if (button)
		return;

	if (!_wcsnicmp(keyName, L"LEFT_TRIGGER", 11)) {
		trigger = &left_trigger;
		keyName += 12;
	} else if (!_wcsnicmp(keyName, L"RIGHT_TRIGGER", 12)) {
		trigger = &right_trigger;
		keyName += 13;
	} else
		throw keyParseError;

	while (*keyName == L' ')
		keyName++;

	if (*keyName == L'>') {
		keyName++;
		while (*keyName == L' ')
			keyName++;
		threshold = _wtoi(keyName);
	}

	*trigger = min(threshold + 1, 255);
}

bool XInputButton::CheckState()
{
	int i;

	if (controller != -1)
		return _CheckState(controller);

	for (i = 0; i < 4; i++) {
		if (_CheckState(i))
			return true;
	}

	return false;
}

bool InputButtonList::ParseKeys(const wchar_t* ptr, bool wndproc_bypass, std::vector<int>& keys, vector<InputButton*>& buttons)
{
	const wchar_t *cur = NULL;
	wstring cur_key;

	while (*ptr) {
		// Skip over whitespace:
		for (; *ptr == L' '; ptr++) {}

		// Mark start of current entry:
		cur = ptr;

		// Scan until the next whitespace or end of string:
		for (; *ptr && *ptr != L' '; ptr++) {}

		// Copy the current entry to a new string (don't modify the
		// string passed from the caller so it can still log properly)
		// and advance pointer unless it is the end of string:
		cur_key = wstring(cur, ptr - cur);
		if (*ptr)
			ptr++;

		// Special case: "no_modifiers" is expanded to exclude all modifiers:
		if (!_wcsicmp(cur_key.c_str(), L"no_modifiers")) {
			buttons.push_back(new VKInputButton(L"NO_CTRL"));
			buttons.push_back(new VKInputButton(L"NO_ALT"));
			buttons.push_back(new VKInputButton(L"NO_SHIFT"));
			// Ctrl, Alt & Shift have left/right independent
			// variants, but Win does not, exclude both:
			buttons.push_back(new VKInputButton(L"NO_LWIN"));
			buttons.push_back(new VKInputButton(L"NO_RWIN"));
		}
		else {
			try {
				VKInputButton* vk = new VKInputButton(cur_key.c_str());
				buttons.push_back(vk);
				if (wndproc_bypass)
					keys.emplace_back(vk->vkey);
			}
			catch (KeyParseError) {
				try {
					buttons.push_back(new XInputButton(cur_key.c_str()));
				}
				catch (KeyParseError) {
					return false;
				}
			}
		}
	}
	return true;
}
std::unordered_map<int, int> key_bypass_count;
InputButtonList::InputButtonList(const wchar_t *keyName, bool wndproc_bypass)
{
	const wchar_t *ptr = keyName, *cur = NULL;
	wstring cur_key;
	std::vector<int> keys;

	while (*ptr) {
		// Skip over whitespace:
		for (; *ptr == L' '; ptr++) {}

		// Mark start of current entry:
		cur = ptr;

		// Scan until the next whitespace or end of string:
		for (; *ptr && *ptr != L' '; ptr++) {}

		// Copy the current entry to a new string (don't modify the
		// string passed from the caller so it can still log properly)
		// and advance pointer unless it is the end of string:
		cur_key = wstring(cur, ptr - cur);
		if (*ptr)
			ptr++;

		// Special case: "no_modifiers" is expanded to exclude all modifiers:
		if (!_wcsicmp(cur_key.c_str(), L"no_modifiers")) {
			buttons.push_back(new VKInputButton(L"NO_CTRL"));
			buttons.push_back(new VKInputButton(L"NO_ALT"));
			buttons.push_back(new VKInputButton(L"NO_SHIFT"));
			// Ctrl, Alt & Shift have left/right independent
			// variants, but Win does not, exclude both:
			buttons.push_back(new VKInputButton(L"NO_LWIN"));
			buttons.push_back(new VKInputButton(L"NO_RWIN"));
		} else {
			try {
				VKInputButton* vk = new VKInputButton(cur_key.c_str());
				buttons.push_back(vk);
				if (wndproc_bypass)
					keys.emplace_back(vk->vkey);
			} catch (KeyParseError) {
				try {
					buttons.push_back(new XInputButton(cur_key.c_str()));
				} catch (KeyParseError) {
					goto fail;
				}
			}
		}
	}

	if (buttons.empty())
		throw keyParseError;

	if (keys.size() > 1)
	{
		for (auto key : keys)
		{
			for (auto _key : keys)
				if (key != _key)
					key_bypass[key].emplace(_key);

			key_bypass_count[key]++;
		}
	}

	return;
fail:
	clear();
	throw keyParseError;
}
InputButtonListDynamic::InputButtonListDynamic(std::wstring* keyPtr, bool wndproc_bypass)
	: InputButtonList(), mKeyPtr(keyPtr), mKey(*keyPtr), wndproc_bypass(wndproc_bypass)
{
	const wchar_t* ptr = keyPtr->c_str();

	if (!ParseKeys(ptr, wndproc_bypass, keys, buttons))
		throw keyParseError;

	if (buttons.empty())
		throw keyParseError;

	if (keys.size() > 1)
	{
		for (auto key : keys)
		{
			key_bypass_count[key]++;
		}
	}

	return;
fail:
	clear();
	throw keyParseError;
}

bool InputButtonListDynamic::CheckState()
{
	std::vector<int> _keys;
	std::vector<InputButton*> _buttons;
	if (*mKeyPtr == mKey)
		goto check_state;

	mKey = *mKeyPtr;

	const wchar_t* ptr = mKeyPtr->c_str();

	if (!ParseKeys(ptr, wndproc_bypass, _keys, _buttons))
		goto check_state;
	if (_buttons.empty())
		goto check_state;

	buttons = _buttons;
	if (_keys.size() > 1)
	{
		for (auto key : _keys)
		{
			key_bypass_count[key]++;
		}
	}

	for (auto key : keys)
	{
		int *pCount = &key_bypass_count[key];
		(*pCount)--;
		if (*pCount == 0)
		{
			for (auto _key : key_bypass[key])
			{
				key_bypass[_key].erase(key);
			}
			key_bypass.erase(key);
		}
		key_bypass_count.erase(key);
	}
	keys = _keys;

check_state:
	return InputButtonList::CheckState();
}

void InputButtonList::clear()
{
	vector<InputButton*>::iterator i;

	for (i = buttons.begin(); i < buttons.end(); i++)
		delete *i;

	buttons.clear();
}

InputButtonList::~InputButtonList()
{
	clear();
}

bool InputButtonList::CheckState()
{
	vector<InputButton*>::iterator i;

	for (i = buttons.begin(); i < buttons.end(); i++) {
		if (!(*i)->CheckState())
			return false;
	}

	return true;
}

static std::vector<class InputAction *> actions;

void RegisterKeyBinding(LPCWSTR iniKey, const wchar_t *keyName,
		shared_ptr<InputListener> listener, int auto_repeat, int down_delay,
		int up_delay, bool wndproc_bypass)
{
	class InputAction *action;
	class InputButton *button;

	// We could potentially only use the InputButtonList here, but that
	// does not work with some of our backwards compatibility key names
	// that contain spaces ("Num blah", "Prnt Scrn"), so we still try to
	// parse the keyName as a single key first.
	try {
		button = new VKInputButton(keyName);
	} catch (KeyParseError) {
		try {
			button = new XInputButton(keyName);
		} catch (KeyParseError) {
			try {
				button = new InputButtonList(keyName, wndproc_bypass);
			} catch (KeyParseError) {
				LogOverlayW(LOG_WARNING, L"WARNING: UNABLE TO PARSE KEY BINDING %s=%s\n",
						iniKey, keyName);
				return;
			}
		}
	}

	if (auto_repeat)
		action = new RepeatingInputAction(button, listener, auto_repeat);
	else if (down_delay || up_delay)
		action = new DelayedInputAction(button, listener, down_delay, up_delay);
	else
		action = new InputAction(button, listener);

	LogInfoW(L"  %s=%s\n", iniKey, keyName);
	actions.push_back(action);
}
void RegisterDynamicKeyBinding(LPCWSTR iniKey, std::wstring* keyPtr,
	shared_ptr<InputListener> listener, int auto_repeat, int down_delay,
	int up_delay, bool wndproc_bypass)
{
	class InputAction* action;
	class InputButton* button;

	// We could potentially only use the InputButtonList here, but that
	// does not work with some of our backwards compatibility key names
	// that contain spaces ("Num blah", "Prnt Scrn"), so we still try to
	// parse the keyName as a single key first.
	try {
		button = new VKInputButtonDynamic(keyPtr);
	}
	catch (KeyParseError) {
		try {
			button = new XInputButtonDynamic(keyPtr);
		}
		catch (KeyParseError) {
			try {
				button = new InputButtonListDynamic(keyPtr, wndproc_bypass);
			}
			catch (KeyParseError) {
				LogOverlayW(LOG_WARNING, L"WARNING: UNABLE TO PARSE KEY BINDING %s=%s\n",
					iniKey, keyPtr->c_str());
				return;
			}
		}
	}

	if (auto_repeat)
		action = new RepeatingInputAction(button, listener, auto_repeat);
	else if (down_delay || up_delay)
		action = new DelayedInputAction(button, listener, down_delay, up_delay);
	else
		action = new InputAction(button, listener);

	LogInfoW(L"  %s=%s\n", iniKey, keyPtr->c_str());
	actions.push_back(action);
}
bool RegisterIniKeyBinding(LPCWSTR app, LPCWSTR iniKey,
		InputCallback<HackerDevice> down_cb, InputCallback<HackerDevice> up_cb, int auto_repeat,
		void *private_data)
{
	shared_ptr<InputCallbacks<HackerDevice>> callbacks = make_shared<InputCallbacks<HackerDevice>>(down_cb, up_cb, private_data);
	wchar_t keyName[MAX_PATH];

	if (!GetIniString(app, iniKey, 0, keyName, MAX_PATH))
		return false;

	RegisterKeyBinding(iniKey, keyName, callbacks, auto_repeat, 0, 0, G->wndproc_bypass_ini_keys);
	return true;
}
bool RegisterIniKeyBinding(LPCWSTR app, LPCWSTR iniKey,
	InputCallback<HackerDeviceDirectMode> down_cb, InputCallback<HackerDeviceDirectMode> up_cb, int auto_repeat,
	void* private_data)
{
	shared_ptr<InputCallbacks<HackerDeviceDirectMode>> callbacks = make_shared<InputCallbacks<HackerDeviceDirectMode>>(down_cb, up_cb, private_data);
	wchar_t keyName[MAX_PATH];

	if (!GetIniString(app, iniKey, 0, keyName, MAX_PATH))
		return false;

	RegisterKeyBinding(iniKey, keyName, callbacks, auto_repeat, 0, 0, G->wndproc_bypass_ini_keys);
	return true;
}
// Format a key binding from the ini file into a user friendly manner, intended
// for cases where we might want to show a key binding on the overlay.
// "no_modifiers VK_F10" -> "F10"
// "ctrl alt no_shift VK_F10" -> "Ctrl+Alt+F10"
wstring user_friendly_ini_key_binding(LPCWSTR app, LPCWSTR iniKey)
{
	wchar_t keyName[MAX_PATH];
	wstring ret;

	if (!GetIniString(app, iniKey, 0, keyName, MAX_PATH))
		return L"<None>";

	std::wistringstream tokens(keyName);
	std::wstring token;

	while (std::getline(tokens, token, L' ')) {
		if (!_wcsnicmp(token.c_str(), L"no_", 3))
			continue;

		if (!_wcsnicmp(token.c_str(), L"VK_", 3))
			token.erase(0, 3);

		if (token.empty())
			continue;

		if (!ret.empty())
			ret += L'+';

		token[0] = towupper(token[0]);
		std::transform(token.begin() + 1, token.end(), token.begin() + 1, ::towlower);

		ret += token;
	}

	return ret;
}
#define caseStringify(x) case x: return string(#x)

string vkToString(int vk) {
	char c[2] = { 0 };
	if (vk >= '0' && vk <= '9') { c[0] = (char)vk; return string(c); }
	if (vk >= 'A' && vk <= 'Z') { c[0] = (char)vk; return string(c); }
	switch (vk) {
		// VK_0 - VK_9 are the same as ASCII '0' - '9' (0x30 - 0x39)
		// 0x40 : unassigned
		// VK_A - VK_Z are the same as ASCII 'A' - 'Z' (0x41 - 0x5A)
		caseStringify(VK_LBUTTON);
		caseStringify(VK_RBUTTON);
		caseStringify(VK_CANCEL);
		caseStringify(VK_MBUTTON);  // NOT contiguous with L & RBUTTON
		caseStringify(VK_XBUTTON1); // NOT contiguous with L & RBUTTON
		caseStringify(VK_XBUTTON2); // NOT contiguous with L & RBUTTON
		caseStringify(VK_BACK);
		caseStringify(VK_TAB);
		caseStringify(VK_CLEAR);
		caseStringify(VK_RETURN);
		caseStringify(VK_SHIFT);
		caseStringify(VK_CONTROL);
		caseStringify(VK_MENU);
		caseStringify(VK_PAUSE);
		caseStringify(VK_CAPITAL);
		caseStringify(VK_KANA);
		caseStringify(VK_JUNJA);
		caseStringify(VK_FINAL);
		caseStringify(VK_KANJI);
		caseStringify(VK_ESCAPE);
		caseStringify(VK_CONVERT);
		caseStringify(VK_NONCONVERT);
		caseStringify(VK_ACCEPT);
		caseStringify(VK_MODECHANGE);
		caseStringify(VK_SPACE);
		caseStringify(VK_PRIOR);
		caseStringify(VK_NEXT);
		caseStringify(VK_END);
		caseStringify(VK_HOME);
		caseStringify(VK_LEFT);
		caseStringify(VK_UP);
		caseStringify(VK_RIGHT);
		caseStringify(VK_DOWN);
		caseStringify(VK_SELECT);
		caseStringify(VK_PRINT);
		caseStringify(VK_EXECUTE);
		caseStringify(VK_SNAPSHOT);
		caseStringify(VK_INSERT);
		caseStringify(VK_DELETE);
		caseStringify(VK_HELP);
		caseStringify(VK_LWIN);
		caseStringify(VK_RWIN);
		caseStringify(VK_APPS);
		caseStringify(VK_SLEEP);
		caseStringify(VK_NUMPAD0);
		caseStringify(VK_NUMPAD1);
		caseStringify(VK_NUMPAD2);
		caseStringify(VK_NUMPAD3);
		caseStringify(VK_NUMPAD4);
		caseStringify(VK_NUMPAD5);
		caseStringify(VK_NUMPAD6);
		caseStringify(VK_NUMPAD7);
		caseStringify(VK_NUMPAD8);
		caseStringify(VK_NUMPAD9);
		caseStringify(VK_MULTIPLY);
		caseStringify(VK_ADD);
		caseStringify(VK_SEPARATOR);
		caseStringify(VK_SUBTRACT);
		caseStringify(VK_DECIMAL);
		caseStringify(VK_DIVIDE);
		caseStringify(VK_F1);
		caseStringify(VK_F2);
		caseStringify(VK_F3);
		caseStringify(VK_F4);
		caseStringify(VK_F5);
		caseStringify(VK_F6);
		caseStringify(VK_F7);
		caseStringify(VK_F8);
		caseStringify(VK_F9);
		caseStringify(VK_F10);
		caseStringify(VK_F11);
		caseStringify(VK_F12);
		caseStringify(VK_F13);
		caseStringify(VK_F14);
		caseStringify(VK_F15);
		caseStringify(VK_F16);
		caseStringify(VK_F17);
		caseStringify(VK_F18);
		caseStringify(VK_F19);
		caseStringify(VK_F20);
		caseStringify(VK_F21);
		caseStringify(VK_F22);
		caseStringify(VK_F23);
		caseStringify(VK_F24);
		caseStringify(VK_NUMLOCK);
		caseStringify(VK_SCROLL);
		caseStringify(VK_OEM_NEC_EQUAL);  // '=' key on numpad
		caseStringify(VK_OEM_FJ_MASSHOU); // 'Unregister word' key
		caseStringify(VK_OEM_FJ_TOUROKU); // 'Register word' key
		caseStringify(VK_OEM_FJ_LOYA);    // 'Left OYAYUBI' key
		caseStringify(VK_OEM_FJ_ROYA);    // 'Right OYAYUBI' key
		caseStringify(VK_LSHIFT);
		caseStringify(VK_RSHIFT);
		caseStringify(VK_LCONTROL);
		caseStringify(VK_RCONTROL);
		caseStringify(VK_LMENU);
		caseStringify(VK_RMENU);
		caseStringify(VK_BROWSER_BACK);
		caseStringify(VK_BROWSER_FORWARD);
		caseStringify(VK_BROWSER_REFRESH);
		caseStringify(VK_BROWSER_STOP);
		caseStringify(VK_BROWSER_SEARCH);
		caseStringify(VK_BROWSER_FAVORITES);
		caseStringify(VK_BROWSER_HOME);
		caseStringify(VK_VOLUME_MUTE);
		caseStringify(VK_VOLUME_DOWN);
		caseStringify(VK_VOLUME_UP);
		caseStringify(VK_MEDIA_NEXT_TRACK);
		caseStringify(VK_MEDIA_PREV_TRACK);
		caseStringify(VK_MEDIA_STOP);
		caseStringify(VK_MEDIA_PLAY_PAUSE);
		caseStringify(VK_LAUNCH_MAIL);
		caseStringify(VK_LAUNCH_MEDIA_SELECT);
		caseStringify(VK_LAUNCH_APP1);
		caseStringify(VK_LAUNCH_APP2);
		caseStringify(VK_OEM_1);      // ';:' for US
		caseStringify(VK_OEM_PLUS);   // '+' any country
		caseStringify(VK_OEM_COMMA);  // ',' any country
		caseStringify(VK_OEM_MINUS);  // '-' any country
		caseStringify(VK_OEM_PERIOD); // '.' any country
		caseStringify(VK_OEM_2);  // '/?' for US
		caseStringify(VK_OEM_3);  // '`~' for US
		caseStringify(VK_OEM_4);  //  '[{' for US
		caseStringify(VK_OEM_5);  //  '\|' for US
		caseStringify(VK_OEM_6);  //  ']}' for US
		caseStringify(VK_OEM_7);  //  ''"' for US
		caseStringify(VK_OEM_8);
		caseStringify(VK_OEM_AX);   //  'AX' key on Japanese AX kbd
		caseStringify(VK_OEM_102);  //  "<>" or "\|" on RT 102-key kbd.
		caseStringify(VK_ICO_HELP); //  Help key on ICO
		caseStringify(VK_ICO_00);   //  00 key on ICO
		caseStringify(VK_PROCESSKEY);
		caseStringify(VK_ICO_CLEAR);
		caseStringify(VK_PACKET);
	}
	c[0] = (char)vk;
	return string(c);
}

std::unordered_map<std::wstring, std::wstring> truegame_ini_keys = 
{
	{L"cyclepaneldisplaymode", L"Ctrl Z"},
	{L"increasedepth", L"Ctrl F4"},
	{L"decreasedepth", L"Ctrl F3"},
	{L"increasepopout", L"Ctrl F6"},
	{L"decreasepopout", L"Ctrl F5"},
	{L"togglestereo", L"Ctrl T"},
	{L"cyclepaneldockposition", L"Ctrl F7"},
	{L"increasepanelopacity", L"Ctrl F2"},
	{L"decreasepanelopacity", L"Ctrl F1"},
};
std::string osd_cycle_display_mode = "Ctrl + Z";
std::string osd_increase_depth = "Ctrl + F4";
std::string osd_decrease_depth = "Ctrl + F3";
std::string osd_increase_popout = "Ctrl + F6";
std::string osd_decrease_popout = "Ctrl + F5";
std::string osd_toggle_stereo = "Ctrl + T";
std::string osd_cycle_docking_position = "Ctrl + F7";
std::string osd_increase_opacity = "Ctrl + F2";
std::string osd_decrease_opacity = "Ctrl + F1";
std::unordered_map<std::wstring, DynamicKey> dynamic_ini_keys;
void DynamicKey::SetValue(std::wstring value)
{
	if (value != L"" && mValue != value && mListener && mIniKey != L"")
	{
		if (!mInputAction)
		{
			int preSize = actions.size();
			RegisterKeyBinding(mIniKey, value.c_str(), mListener, mAuto_repeat, mDown_delay, mUp_delay, mWndproc_bypass);
			if (preSize + 1 == actions.size()) {
				mInputAction = *(actions.rbegin());
				mValue = value;
			}
		}
		else {
			InputButton* newButton = nullptr;
			try {
				newButton = new VKInputButton(value.c_str());
			}
			catch (KeyParseError) {
				try {
					newButton = new XInputButton(value.c_str());
				}
				catch (KeyParseError) {
					try {
						newButton = new InputButtonList(value.c_str(), mWndproc_bypass);
					}
					catch (KeyParseError) {
						LogOverlayW(LOG_WARNING, L"WARNING: UNABLE TO PARSE KEY BINDING %s=%s\n",
							mIniKey, value.c_str());
						return;
					}
				}
			}
			if (newButton)
			{
				if (mInputAction->button)
					delete mInputAction->button;
				mInputAction->button = newButton;
				mValue = value;
			}
		}
	} 
}
void DynamicKey::SetListener(LPCWSTR iniKey, std::shared_ptr<InputListener> listener, int auto_repeat, int down_delay, int up_delay, bool wndproc_bypass)
{
	mIniKey = iniKey;
	mListener = listener;
	mDown_delay = down_delay;
	mUp_delay = up_delay;
	mAuto_repeat = auto_repeat;
	mWndproc_bypass = wndproc_bypass;
};
bool truegame_ini_key_binding(std::wstring app, LPCWSTR iniKey)
{
	wstring tgkey;
	string tgkeyOSD;

	std::wistringstream tokens(iniKey);
	std::wstring token;
	int iKey = -1;
	int x = 0;
	
	bool alt = false;
	bool shift = false;
	bool ctrl = false;

	while (std::getline(tokens, token, L',') && x < 4) {
		token[0] = towupper(token[0]);
		std::transform(token.begin() + 1, token.end(), token.begin() + 1, ::towlower);
		if (token.empty())
			return false;
		switch (x)
		{
		case 0:
			iKey = std::stoi(token);
			if (iKey < 0)
				return false;
			tgkeyOSD = vkToString(iKey);
			if (tgkeyOSD.empty())
				return false;
			if (!_strnicmp(tgkeyOSD.c_str(), "VK_", 3))
				tgkeyOSD.erase(0, 3);
			tgkey = std::wstring_convert<std::codecvt_utf8<wchar_t>>().from_bytes(tgkeyOSD);
			break;
		case 1:
			if (wcslen(token.c_str()) != 1)
				return false;
			if (!_wcsnicmp(token.c_str(), L"1", 1))
				alt = true;
			else if (_wcsnicmp(token.c_str(), L"0", 1))
				return false;
			break;
		case 2:
			if (wcslen(token.c_str()) != 1)
				return false;
			if (!_wcsnicmp(token.c_str(), L"1", 1))
				ctrl = true;
			else if (_wcsnicmp(token.c_str(), L"0", 1))
				return false;
			break;
		case 3:
			if (wcslen(token.c_str()) != 1)
				return false;
			if (!_wcsnicmp(token.c_str(), L"1", 1))
				shift = true;
			else if (_wcsnicmp(token.c_str(), L"0", 1))
				return false;
			break;
		}
		x++;
	}
	if (x != 4)
		return false;
	if (shift) {
		std::wstring shift = L"shift ";
		tgkey.insert(tgkey.begin(), shift.begin(), shift.end());
		std::string osd = "Shift + ";
		tgkeyOSD.insert(tgkeyOSD.begin(), osd.begin(), osd.end());
	}
	if (ctrl)
	{
		std::wstring ctrl = L"ctrl ";
		tgkey.insert(tgkey.begin(), ctrl.begin(), ctrl.end());
		std::string osd = "Ctrl + ";
		tgkeyOSD.insert(tgkeyOSD.begin(), osd.begin(), osd.end());
	}
	if (alt)
	{
		std::wstring alt = L"alt ";
		tgkey.insert(tgkey.begin(), alt.begin(), alt.end());
		std::string osd = "Alt + ";
		tgkeyOSD.insert(tgkeyOSD.begin(), osd.begin(), osd.end());
	}
	std::transform(app.begin(), app.end(), app.begin(), ::towlower);
	truegame_ini_keys[app] = tgkey;

	if (app == L"cyclepaneldisplaymode")
		osd_cycle_display_mode = tgkeyOSD;
	else if (app == L"increasedepth")
		osd_increase_depth = tgkeyOSD;
	else if (app == L"decreasedepth")
		osd_decrease_depth = tgkeyOSD;
	else if (app == L"increasepopout")
		osd_increase_popout = tgkeyOSD;
	else if (app == L"decreasepopout")
		osd_decrease_popout = tgkeyOSD;
	else if (app == L"togglestereo")
		osd_toggle_stereo = tgkeyOSD;
	else if (app == L"cyclepaneldockposition")
		osd_cycle_docking_position = tgkeyOSD;
	else if (app == L"increasepanelopacity")
		osd_increase_opacity = tgkeyOSD;
	else if (app == L"decreasepanelopacity")
		osd_decrease_opacity = tgkeyOSD;

	return true;
}

void ClearKeyBindings()
{
	std::vector<class InputAction *>::iterator i;

	for (i = actions.begin(); i != actions.end(); i++)
		delete *i;

	actions.clear();
}

static bool CheckForegroundWindow()
{
	DWORD pid;

	if (!G->check_foreground_window)
		return true;

	GetWindowThreadProcessId(GetForegroundWindow(), &pid);

	return (pid == GetCurrentProcessId());
}

bool DispatchInputEvents(HackerDevice *device)
{
	std::vector<class InputAction *>::iterator i;
	class InputAction *action;
	bool input_processed = false;
	static time_t last_time = 0;
	time_t now = time(NULL);
	int j;

	if (!CheckForegroundWindow())
		return false;

	for (j = 0; j < 4; j++) {
		// Stagger polling controllers that were not connected last
		// frame over four seconds to minimise performance impact,
		// which has been observed to be extremely significant.
		if (!XInputState[j].connected && ((now == last_time) || (now % 4 != j)))
			continue;

		XInputState[j].connected =
			(_XInputGetState(j, &XInputState[j].state) == ERROR_SUCCESS);
	}

	last_time = now;

	for (i = actions.begin(); i != actions.end(); i++) {
		action = *i;

		input_processed |= action->Dispatch(device);
	}

	return input_processed;
}
bool DispatchInputEvents(HackerDeviceDirectMode* device)
{
	std::vector<class InputAction*>::iterator i;
	class InputAction* action;
	bool input_processed = false;
	static time_t last_time = 0;
	time_t now = time(NULL);
	int j;

	if (!CheckForegroundWindow())
		return false;

	for (j = 0; j < 4; j++) {
		// Stagger polling controllers that were not connected last
		// frame over four seconds to minimise performance impact,
		// which has been observed to be extremely significant.
		if (!XInputState[j].connected && ((now == last_time) || (now % 4 != j)))
			continue;

		XInputState[j].connected =
			(_XInputGetState(j, &XInputState[j].state) == ERROR_SUCCESS);
	}

	last_time = now;

	for (i = actions.begin(); i != actions.end(); i++) {
		action = *i;

		input_processed |= action->Dispatch(device);
	}

	return input_processed;
}

bool VKInputButtonDynamic::CheckState()
{
	if (*mKeyPtr == mKey)
		return VKInputButton::CheckState();

	mKey = *mKeyPtr;

	const wchar_t* keyName = mKeyPtr->c_str();
	bool _invert = false;
	int _vkey = -1;
	if (!_wcsnicmp(keyName, L"no_", 3)) {
		_invert = true;
		keyName += 3;
	}

	_vkey = ParseVKey(keyName);
	if (_vkey >= 0)
	{
		vkey = _vkey;
		invert = _invert;
	}
	return VKInputButton::CheckState();
}

bool XInputButtonDynamic::CheckState()
{
	int i, threshold = XINPUT_GAMEPAD_TRIGGER_THRESHOLD;
	::byte* trigger;

	if (*mKeyPtr == mKey)
		goto check_state;

	mKey = *mKeyPtr;

	const wchar_t* keyName = mKeyPtr->c_str();
	bool _invert = false;
	int _controller = -1;
	WORD _button = 0;

	if (!_wcsnicmp(keyName, L"no_", 3)) {
		_invert = true;
		keyName += 3;
	}

	if (_wcsnicmp(keyName, L"XB", 2))
		goto check_state;
	keyName += 2;

	if (*keyName >= L'1' && *keyName <= L'4') {
		_controller = *keyName - L'1';
		keyName++;
	}

	if (*keyName != L'_')
		goto check_state;
	keyName++;

	for (i = 0; i < ARRAYSIZE(XInputButtons); i++) {
		if (!_wcsicmp(keyName, XInputButtons[i].name)) {
			_button = XInputButtons[i].val;
			break;
		}
	}

	if (!_wcsicmp(keyName, L"GUIDE"))
		SwitchToXinpuGetStateEx();

	if (_button) {
		controller = _controller;
		button = _button;
		invert = _invert;
		goto check_state;
	}

	if (!_wcsnicmp(keyName, L"LEFT_TRIGGER", 11)) {
		trigger = &left_trigger;
		keyName += 12;
	}
	else if (!_wcsnicmp(keyName, L"RIGHT_TRIGGER", 12)) {
		trigger = &right_trigger;
		keyName += 13;
	}
	else
		goto check_state;

	while (*keyName == L' ')
		keyName++;

	if (*keyName == L'>') {
		keyName++;
		while (*keyName == L' ')
			keyName++;
		threshold = _wtoi(keyName);
	}

	*trigger = min(threshold + 1, 255);

	controller = _controller;
	button = _button;
	invert = _invert;

check_state:
	return XInputButton::CheckState();
}
