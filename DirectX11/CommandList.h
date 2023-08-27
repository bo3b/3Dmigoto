#pragma once

#include <memory>
#include <unordered_map>
#include <unordered_set>
#include <forward_list>
#include <d3d11_1.h>
#include <DirectXMath.h>
#include <util.h>
#include <nvapi.h>

#include "DrawCallInfo.h"
#include "ResourceHash.h"

#include "GameProfile_generated.h"
// Used to prevent typos leading to infinite recursion (or at least overflowing
// the real stack) due to a section running itself or a circular reference. 64
// should be more than generous - I don't want it to be too low and stifle
// people's imagination, but I'd be very surprised if anyone ever has a
// legitimate need to exceed this:
#define MAX_COMMAND_LIST_RECURSION 64

// Forward declarations instead of #includes to resolve circular includes (we
// include Hacker*.h, which includes Globals.h, which includes us):
class HackerDevice;
class HackerContext;
class HackerDeviceDirectMode;
class HackerContextDirectMode;
class HackerRasterizerState;
enum class FrameAnalysisOptions;
class ResourceCopyTarget;

template <class HackerDevice, class HackerContext>
class CommandListState {
public:
	HackerDevice *mHackerDevice;
	HackerContext *mHackerContext;
	ID3D11Device1 *mOrigDevice1;
	ID3D11DeviceContext1 *mOrigContext1;

	// Used to avoid querying the render target dimensions twice in the
	// common case we are going to store both width & height in separate
	// ini params:
	float rt_width, rt_height;
	DrawCallInfo *call_info;
	bool post;
	bool aborted;

	bool scissor_valid;
	D3D11_RECT scissor_rects[D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE];

	// If set this resource is in some way related to the command list
	// invocation - a constant buffer we are analysing, a render target
	// being cleared, etc.
	ResourceCopyTarget *this_target;
	ID3D11Resource **resource;
	ID3D11View *view;

	// TODO: Cursor info and resources would be better off being cached
	// somewhere that is updated at most once per frame rather than once
	// per command list execution, and we would ideally skip the resource
	// creation if the cursor is unchanged.
	CURSORINFO cursor_info;
	POINT cursor_window_coords;
	ICONINFO cursor_info_ex;
	ID3D11Texture2D *cursor_mask_tex;
	ID3D11Texture2D *cursor_color_tex;
	ID3D11ShaderResourceView *cursor_mask_view;
	ID3D11ShaderResourceView *cursor_color_view;
	RECT window_rect;

	int recursion;
	int extra_indent;
	LARGE_INTEGER profiling_time_recursive;

	// Anything that needs to be updated at the end of the command list:
	bool update_params;

	CommandListState();
	~CommandListState();
};

class CommandListCommand {
public:
	wstring ini_line;

	// For performance metrics:
	LARGE_INTEGER pre_time_spent;
	LARGE_INTEGER post_time_spent;
	unsigned pre_executions;
	unsigned post_executions;

	virtual ~CommandListCommand() {};

	virtual void run(CommandListState<HackerDevice, HackerContext>*) = 0;
	virtual void run(CommandListState<HackerDeviceDirectMode, HackerContextDirectMode>*) = 0;
	virtual bool optimise(HackerDevice *device) { return false; }
	virtual bool optimise(HackerDeviceDirectMode* device) { return false; }
	virtual bool noop(bool post, bool ignore_cto_pre, bool ignore_cto_post) { return false; }
};

enum class VariableFlags {
	NONE            = 0,
	GLOBAL          = 0x00000001,
	PERSIST         = 0x00000002,
	INVALID         = (signed)0xffffffff,
};
SENSIBLE_ENUM(VariableFlags);
static EnumName_t<const wchar_t *, VariableFlags> VariableFlagNames[] = {
	{L"global", VariableFlags::GLOBAL},
	{L"persist", VariableFlags::PERSIST},

	{NULL, VariableFlags::INVALID} // End of list marker
};

class Variable {
protected:
	virtual void _set_fval(float fval, bool persist = false) = 0;
public:
	wstring name;
	VariableFlags flags;
	virtual float* get_pval() = 0;
	virtual void set_fval(float fval) { _set_fval(fval); };
	Variable() {};
	Variable(wstring name, VariableFlags flags) :
		name(name), flags(flags)
	{
	};
	Variable& operator=(const float& val)
	{
		set_fval(val);
		return *this;
	}
	operator float()
	{
		return *get_pval();
	}
	Variable& operator+=(const float& val) {
		set_fval(*get_pval() + val);
		return *this;
	}
	Variable& operator*=(const float& val) {
		set_fval(*get_pval() * val);
		return *this;
	}
};
class IniGlobal;
class PersistentIniGlobal : public Variable {
protected:
	void _set_fval(float fval, bool persist) override;
public:
	float _fval;
	IniGlobal* pVar;
	float* get_pval() override { return &_fval; };
	void set_fval(float fval) override;
	PersistentIniGlobal() {};
	PersistentIniGlobal(IniGlobal* pVar);
	PersistentIniGlobal& operator=(const float& val)
	{
		set_fval(val);
		return *this;
	}
	operator float()
	{
		return *get_pval();
	}
	PersistentIniGlobal& operator+=(const float& val) {
		set_fval(*get_pval() + val);
		return *this;
	}
	PersistentIniGlobal& operator*=(const float& val) {
		set_fval(*get_pval() * val);
		return *this;
	}
};
class IniGlobal : public Variable{
private:
	float* _pVal;
protected:
	void _set_fval(float fval, bool persist) override { *_pVal = fval; };
public:
	float* get_pval() override { return _pVal; };
	PersistentIniGlobal persist;;
	void set_fval_persist(float fval, bool persist);
	IniGlobal(wstring name, float* pVal, VariableFlags flags) : Variable(name, flags), _pVal(pVal)//, persist(PersistentIniGlobal(this))
	{
	};
	IniGlobal& operator=(const float& val)
	{
		set_fval(val);
		return *this;
	}
	operator float()
	{
		return *get_pval();
	}
	IniGlobal& operator+=(const float& val) {
		set_fval(*get_pval() + val);
		return *this;
	}
	IniGlobal& operator*=(const float& val) {
		set_fval(*get_pval() * val);
		return *this;
	}
};
template<typename P>
class IniGlobalType : public IniGlobal {
private:
	float fVal;
	P* __pVal;
protected:
	void _set_fval(float fval, bool persist) override
	{
		IniGlobal::_set_fval(fval, persist);
		*(__pVal) = (P)fval;
	};
public:
	IniGlobalType<P>(wstring name, P* pVal, VariableFlags flags) : IniGlobal(name, &fVal, flags), __pVal(pVal), fVal((float)(*pVal))
	{
	};
	IniGlobalType<P>& operator=(const float& val)
	{
		set_fval(val);
		return *this;
	}
	operator float()
	{
		return *get_pval();
	}
	IniGlobalType<P>& operator+=(const float& val) {
		set_fval(*get_pval() + val);
		return *this;
	}
	IniGlobalType<P>& operator*=(const float& val) {
		set_fval(*get_pval() * val);
		return *this;
	}
};
template<typename T>
class IniGlobalWrapper
{
private:
	T* iniGlobal;
public:
	IniGlobalWrapper() : iniGlobal(nullptr) {};
	IniGlobalWrapper(T* iniGlobal) : iniGlobal(iniGlobal) {};
	IniGlobalWrapper& operator=(const float& val)
	{
		iniGlobal->set_fval(val);
		return *this;
	}
	operator float()
	{
		return *iniGlobal->get_pval();
	}
	IniGlobalWrapper& operator++() {
		iniGlobal->set_fval(*iniGlobal->get_pval() + 1);
		return *this;
	}
	IniGlobalWrapper& operator--() {
		iniGlobal->set_fval(*iniGlobal->get_pval() - 1);
		return *this;
	}
	// Postfix increment operator (num++)
	IniGlobalWrapper operator++(int) {
		IniGlobalWrapper tmp(*this);
		operator++();
		return tmp;
	}

	// Postfix decrement operator (num--)
	IniGlobalWrapper operator--(int) {
		IniGlobalWrapper tmp(*this);
		operator--();
		return tmp;
	}
};
template<typename P>
class IniGlobalTypeReadOnly : public IniGlobalType<P> {
protected:
	void _set_fval(float fval, bool persist) override {};
public:
	IniGlobalTypeReadOnly<P>(wstring name, P* pVal, VariableFlags flags) : IniGlobalType<P>(name, pVal, flags)
	{
	};
	IniGlobalTypeReadOnly<P>& operator=(const float& val)
	{
		set_fval(val);
		return *this;
	}
	operator float()
	{
		return *get_pval();
	}
	IniGlobalTypeReadOnly<P>& operator+=(const float& val) {
		set_fval(*get_pval() + val);
		return *this;
	}
	IniGlobalTypeReadOnly<P>& operator*=(const float& val) {
		set_fval(*get_pval() * val);
		return *this;
	}
};
class CommandListVariable : public Variable {
private:
	float _fval;
protected:
	void _set_fval(float fval, bool persist) override { _fval = fval; };
public:
	float* get_pval() override { return &_fval; };
	CommandListVariable(wstring name, float fval, VariableFlags flags) : Variable(name, flags), _fval(fval)
	{};
	CommandListVariable& operator=(const float& val)
	{
		set_fval(val);
		return *this;
	}
	operator float()
	{
		return *get_pval();
	}
	CommandListVariable& operator+=(const float& val) {
		set_fval(*get_pval() + val);
		return *this;
	}
	CommandListVariable& operator*=(const float& val) {
		set_fval(*get_pval() * val);
		return *this;
	}
};
class PersistIniGlobal : public CommandListCommand {
public:
	PersistentIniGlobal* global;

	PersistIniGlobal() :
		global(NULL)
	{}

	void run(CommandListState<HackerDevice, HackerContext>*) override;
	void run(CommandListState<HackerDeviceDirectMode, HackerContextDirectMode>*) override;

	template<class HackerDevice, class HackerContext>
	void RunPersistIniGlobal(CommandListState<HackerDevice, HackerContext>* state);
};
class PersistSeparation : public CommandListCommand {
public:
	
	PersistSeparation()
	{};

	void run(CommandListState<HackerDevice, HackerContext>*) override;
	void run(CommandListState<HackerDeviceDirectMode, HackerContextDirectMode>*) override;

	template<class HackerDevice, class HackerContext>
	void RunPersistSeparation(CommandListState<HackerDevice, HackerContext>* state);
};
class PersistConvergence : public CommandListCommand {
public:

	PersistConvergence()
	{};

	void run(CommandListState<HackerDevice, HackerContext>*) override;
	void run(CommandListState<HackerDeviceDirectMode, HackerContextDirectMode>*) override;

	template<class HackerDevice, class HackerContext>
	void RunPersistConvergence(CommandListState<HackerDevice, HackerContext>* state);
};
class AutoConvVariable : public IniGlobal {
protected:
	void _set_fval(float fval, bool persist) override;
public:
	/*{ 
		Variable::fval(fval);
		G->dm_auto_conv_params_dirty = true;
	};*/
	AutoConvVariable(wstring name, float* pVal, VariableFlags flags) :
		IniGlobal(name, pVal, flags)
	{};
	AutoConvVariable& operator=(const float& val)
	{
		set_fval(val);
		return *this;
	}
	operator float()
	{
		return *get_pval();
	}
	AutoConvVariable& operator+=(const float& val) {
		set_fval(*get_pval() + val);
		return *this;
	}
	AutoConvVariable& operator*=(const float& val) {
		set_fval(*get_pval() * val);
		return *this;
	}
};
//class ConvergenceIniGlobal : public IniGlobal {
////private:
//	//float _fval;
//protected:
//	void _set_fval(float fval, bool persist) override;
//public:
//	//void set_fval(float fval, bool persist = false) override;
//	ConvergenceIniGlobal(wstring name, float *pVal, VariableFlags flags) :
//		IniGlobal(name, pVal, flags)//,// _fval(fval)
//	{};
//	ConvergenceIniGlobal& operator=(const float& val)
//	{
//		set_fval(val);
//		return *this;
//	}
//	operator float()
//	{
//		return *get_pval();
//	}
//	ConvergenceIniGlobal& operator+=(const float& val) {
//		set_fval(*get_pval() + val);
//		return *this;
//	}
//	ConvergenceIniGlobal& operator*=(const float& val) {
//		set_fval(*get_pval() * val);
//		return *this;
//	}
//};

class DepthIniGlobal : public IniGlobal {
//private:
//	float _fval;
protected:
	void _set_fval(float fval, bool persist) override;
public:
	//void set_fval(float fval, bool persist = false) override;
	DepthIniGlobal(wstring name, float *pVal, VariableFlags flags) :
		IniGlobal(name, pVal, flags)//, _fval(pval)
	{};
	DepthIniGlobal& operator=(const float& val)
	{
		set_fval(val);
		return *this;
	}
	operator float()
	{
		return *get_pval();
	}
	DepthIniGlobal& operator+=(const float& val) {
		set_fval(*get_pval() + val);
		return *this;
	}
	DepthIniGlobal& operator*=(const float& val) {
		set_fval(*get_pval() * val);
		return *this;
	}
};
class PopoutIniGlobal : public IniGlobal {
protected:
	void _set_fval(float fval, bool persist) override;
public:
	PopoutIniGlobal(wstring name, float* pVal, VariableFlags flags) :
		IniGlobal(name, pVal, flags)
	{};
	PopoutIniGlobal& operator=(const float& val)
	{
		set_fval(val);
		return *this;
	}
	operator float()
	{
		return *get_pval();
	}
	PopoutIniGlobal& operator+=(const float& val) {
		set_fval(*get_pval() + val);
		return *this;
	}
	PopoutIniGlobal& operator*=(const float& val) {
		set_fval(*get_pval() * val);
		return *this;
	}
};
template<typename P>
class AutoConvVariableType : public IniGlobalType<P> {
public:
	AutoConvVariableType<P>(wstring name, P* pVal, VariableFlags flags) :
		IniGlobalType<P>(name, pVal, flags)
	{};
	AutoConvVariableType<P>& operator=(const float& val)
	{
		set_fval(val);
		return *this;
	}
	operator float()
	{
		return *get_pval();
	}
	AutoConvVariableType& operator+=(const float& val) {
		set_fval(*get_pval() + val);
		return *this;
	}
	AutoConvVariableType& operator*=(const float& val) {
		set_fval(*get_pval() * val);
		return *this;
	}
};
class AutoHudVariable : public IniGlobal {
protected:
	void _set_fval(float fval, bool persist) override;
public:
	//{
	//	Variable::fval(fval);
	//	G->dm_auto_hud_params_dirty = true;
	//};
	AutoHudVariable(wstring name, float* pVal, VariableFlags flags) :
		IniGlobal(name, pVal, flags)
	{};
	AutoHudVariable& operator=(const float& val)
	{
		set_fval(val);
		return *this;
	}
	operator float()
	{
		return *get_pval();
	}
	AutoHudVariable& operator+=(const float& val) {
		set_fval(*get_pval() + val);
		return *this;
	}
	AutoHudVariable& operator*=(const float& val) {
		set_fval(*get_pval() * val);
		return *this;
	}
};
template<typename P>
class AutoHudVariableType : public IniGlobalType<P> {
public:
	AutoHudVariableType<P>(wstring name, P* pVal, VariableFlags flags) :
		IniGlobalType<P>(name, pVal, flags)
	{};
	AutoHudVariableType<P>& operator=(const float& val)
	{
		set_fval(val);
		return *this;
	}
	operator float()
	{
		return *get_pval();
	}
	AutoHudVariableType<P>& operator+=(const float& val) {
		set_fval(*get_pval() + val);
		return *this;
	}
	AutoHudVariableType<P>& operator*=(const float& val) {
		set_fval(*get_pval() * val);
		return *this;
	}
};
typedef std::unordered_map<std::wstring, std::unique_ptr<Variable>> GlobalVariables;
extern GlobalVariables command_list_globals;
extern std::unordered_map<std::wstring, std::unique_ptr<IniGlobal>> command_list_ini_globals;
extern std::vector<Variable*> persistent_variables;
extern std::vector<PersistentIniGlobal*> persistent_ini_global_variables;

// The scope object is used to declare local variables in a command list. The
// multiple levels are to isolate variables declared inside if blocks from
// being accessed in a parent or sibling scope, while allowing variables
// declared in a parent scope to be used in an if block. This scope object is
// only used during command list parsing - once allocated the commands and
// operands referencing these variables will point directly to the variable
// objects to avoid slow lookups at runtime, and the scope object will be
// cleared to save memory (with some refactoring we could potentially even
// remove it from the CommandList class altogether).
typedef std::forward_list<std::unordered_map<std::wstring, CommandListVariable*>> CommandListScope;

class CommandList {
public:
	// Using vector of pointers to allow mixed types, and shared_ptr to handle
	// destruction of each object:
	typedef std::vector<std::shared_ptr<CommandListCommand>> Commands;
	Commands commands;

	// For local/static variables. These are only used in the main pre
	// command list as the post command list and any sub command lists (if
	// blocks, etc) shares the same local variables and scope object as the
	// pre list. static_vars used to hold the variables in the pre command
	// list so they can be freed along with the command list, but at
	// runtime they are accessed directly by pointer. forward_list is used
	// because it doesn't invalidate pointers on insertion like vectors do.
	std::forward_list<CommandListVariable> static_vars;
	CommandListScope *scope;

	// For performance metrics:
	wstring ini_section;
	bool post;
	LARGE_INTEGER time_spent_inclusive;
	LARGE_INTEGER time_spent_exclusive;
	unsigned executions;

	void clear();

	CommandList() :
		post(false),
		scope(NULL)
	{}
};

extern std::vector<CommandList*> registered_command_lists;
extern std::unordered_set<CommandList*> command_lists_profiling;
extern std::unordered_set<CommandListCommand*> command_lists_cmd_profiling;

// Forward declaration to avoid circular reference since Override.h includes
// HackerDevice.h includes HackerContext.h includes CommandList.h
class PresetOverride;

class PresetCommand : public CommandListCommand {
public:
	PresetOverride *preset;
	bool exclude;

	PresetCommand() :
		preset(NULL),
		exclude(false)
	{}

	void run(CommandListState<HackerDevice, HackerContext>*) override;
	void run(CommandListState<HackerDeviceDirectMode, HackerContextDirectMode>*) override;

	template <class HackerDevice, class HackerContext>
	void RunPresetCommand(CommandListState<HackerDevice, HackerContext>* state);
};

class ExplicitCommandListSection
{
public:
	CommandList command_list;
	CommandList post_command_list;
};

typedef std::unordered_map<std::wstring, class ExplicitCommandListSection> ExplicitCommandListSections;
extern ExplicitCommandListSections explicitCommandListSections;

class RunExplicitCommandList : public CommandListCommand {
public:
	ExplicitCommandListSection *command_list_section;
	bool run_pre_and_post_together;

	RunExplicitCommandList() :
		command_list_section(NULL),
		run_pre_and_post_together(false)
	{}

	void run(CommandListState<HackerDevice, HackerContext>*) override;
	void run(CommandListState<HackerDeviceDirectMode, HackerContextDirectMode>*) override;
	bool noop(bool post, bool ignore_cto_pre, bool ignore_cto_post) override;

	template <class HackerDevice, class HackerContext>
	void _RunExplicitCommandList(CommandListState<HackerDevice, HackerContext>* state);
};

// XXX: If this is ever used for a purpose other than ShaderRegex in the future
// make sure the unlink_command_lists_and_filter_index function won't break
// whatever it is you are using it for.
class RunLinkedCommandList : public CommandListCommand {
public:
	CommandList *link;

	RunLinkedCommandList(CommandList *link) :
		link(link)
	{}

	void run(CommandListState<HackerDevice, HackerContext>*) override;
	void run(CommandListState<HackerDeviceDirectMode, HackerContextDirectMode>*) override;
	bool noop(bool post, bool ignore_cto_pre, bool ignore_cto_post) override;

	template <class HackerDevice, class HackerContext>
	void _RunLinkedCommandList(CommandListState<HackerDevice, HackerContext>* state);
};

// https://msdn.microsoft.com/en-us/library/windows/desktop/gg615083(v=vs.85).aspx
enum class D3DCompileFlags {
	DEBUG                              = (1 << 0),
	SKIP_VALIDATION                    = (1 << 1),
	SKIP_OPTIMIZATION                  = (1 << 2),
	PACK_MATRIX_ROW_MAJOR              = (1 << 3),
	PACK_MATRIX_COLUMN_MAJOR           = (1 << 4),
	PARTIAL_PRECISION                  = (1 << 5),
	FORCE_VS_SOFTWARE_NO_OPT           = (1 << 6),
	FORCE_PS_SOFTWARE_NO_OPT           = (1 << 7),
	NO_PRESHADER                       = (1 << 8),
	AVOID_FLOW_CONTROL                 = (1 << 9),
	PREFER_FLOW_CONTROL                = (1 << 10),
	ENABLE_STRICTNESS                  = (1 << 11),
	ENABLE_BACKWARDS_COMPATIBILITY     = (1 << 12),
	IEEE_STRICTNESS                    = (1 << 13),
	OPTIMIZATION_LEVEL0                = (1 << 14),
	OPTIMIZATION_LEVEL1                = 0,
	OPTIMIZATION_LEVEL2                = ((1 << 14) | (1 << 15)),
	OPTIMIZATION_LEVEL3                = (1 << 15),
	WARNINGS_ARE_ERRORS                = (1 << 18),
	RESOURCES_MAY_ALIAS                = (1 << 19),
	ENABLE_UNBOUNDED_DESCRIPTOR_TABLES = (1 << 20),
	ALL_RESOURCES_BOUND                = (1 << 21),
	INVALID                            = (signed)0xffffffff,
};
SENSIBLE_ENUM(D3DCompileFlags);
static EnumName_t<const wchar_t *, D3DCompileFlags> D3DCompileFlagNames[] = {
	{L"debug", D3DCompileFlags::DEBUG},
	{L"skip_validation", D3DCompileFlags::SKIP_VALIDATION},
	{L"skip_optimization", D3DCompileFlags::SKIP_OPTIMIZATION},
	{L"pack_matrix_row_major", D3DCompileFlags::PACK_MATRIX_ROW_MAJOR},
	{L"pack_matrix_column_major", D3DCompileFlags::PACK_MATRIX_COLUMN_MAJOR},
	{L"partial_precision", D3DCompileFlags::PARTIAL_PRECISION},
	{L"force_vs_software_no_opt", D3DCompileFlags::FORCE_VS_SOFTWARE_NO_OPT},
	{L"force_ps_software_no_opt", D3DCompileFlags::FORCE_PS_SOFTWARE_NO_OPT},
	{L"no_preshader", D3DCompileFlags::NO_PRESHADER},
	{L"avoid_flow_control", D3DCompileFlags::AVOID_FLOW_CONTROL},
	{L"prefer_flow_control", D3DCompileFlags::PREFER_FLOW_CONTROL},
	{L"enable_strictness", D3DCompileFlags::ENABLE_STRICTNESS},
	{L"enable_backwards_compatibility", D3DCompileFlags::ENABLE_BACKWARDS_COMPATIBILITY},
	{L"ieee_strictness", D3DCompileFlags::IEEE_STRICTNESS},
	{L"optimization_level0", D3DCompileFlags::OPTIMIZATION_LEVEL0},
	{L"optimization_level1", D3DCompileFlags::OPTIMIZATION_LEVEL1},
	{L"optimization_level2", D3DCompileFlags::OPTIMIZATION_LEVEL2},
	{L"optimization_level3", D3DCompileFlags::OPTIMIZATION_LEVEL3},
	{L"warnings_are_errors", D3DCompileFlags::WARNINGS_ARE_ERRORS},
	// d3dcompiler47 only, but they won't hurt and adding them now means we
	// can use them when we do migrate later:
	{L"resources_may_alias", D3DCompileFlags::RESOURCES_MAY_ALIAS},
	{L"enable_unbounded_descriptor_tables", D3DCompileFlags::ENABLE_UNBOUNDED_DESCRIPTOR_TABLES},
	{L"all_resources_bound", D3DCompileFlags::ALL_RESOURCES_BOUND},
	{NULL, D3DCompileFlags::INVALID} // End of list marker
};

class CustomShader
{
public:
	//new addition
	bool vs_patch, hs_patch, ds_patch, gs_patch, ps_patch, cs_patch;
	std::wstring vs_filename, hs_filename, ds_filename, gs_filename, ps_filename, cs_filename;
	FILETIME vs_write, hs_write, ds_write, gs_write, ps_write, cs_write;

	bool vs_override, hs_override, ds_override, gs_override, ps_override, cs_override;
	D3DCompileFlags compile_flags;
	ID3D11VertexShader *vs;
	ID3D11HullShader *hs;
	ID3D11DomainShader *ds;
	ID3D11GeometryShader *gs;
	ID3D11PixelShader *ps;
	ID3D11ComputeShader *cs;

	ID3DBlob *vs_bytecode, *hs_bytecode, *ds_bytecode;
	ID3DBlob *gs_bytecode, *ps_bytecode, *cs_bytecode;

	int blend_override;
	D3D11_BLEND_DESC blend_desc;
	D3D11_BLEND_DESC blend_mask;
	ID3D11BlendState *blend_state;
	FLOAT blend_factor[4], blend_factor_merge_mask[4];
	UINT blend_sample_mask, blend_sample_mask_merge_mask;

	int depth_stencil_override;
	D3D11_DEPTH_STENCIL_DESC depth_stencil_desc;
	D3D11_DEPTH_STENCIL_DESC depth_stencil_mask;
	ID3D11DepthStencilState *depth_stencil_state;
	UINT stencil_ref, stencil_ref_mask;

	int rs_override;
	D3D11_RASTERIZER_DESC rs_desc;
	D3D11_RASTERIZER_DESC rs_mask;
	ID3D11RasterizerState *rs_state;
	//ID3D11RasterizerState *rs_state_default_override;
	//D3D11_RASTERIZER_DESC1 rs_desc1;


	int sampler_override;
	D3D11_SAMPLER_DESC sampler_desc;
	ID3D11SamplerState* sampler_state;

	D3D11_PRIMITIVE_TOPOLOGY topology;

	CommandList command_list;
	CommandList post_command_list;

	bool substantiated;

	int max_executions_per_frame;
	unsigned frame_no;
	int executions_this_frame;

	HackerDevice *mHackerDevice;
	bool restore_viewports;
	bool restore_om_state;
	//bool dm_duplicate;

	CustomShader();
	~CustomShader();

	bool compile(char type, wchar_t *filename, const wstring *wname, const wstring *mod_namespace);

	void _substantiate(HackerDevice* pHackerDevice, ID3D11Device1* pOrigDevice);
	void _substantiate(HackerDeviceDirectMode* pHackerDevice, ID3D11Device1* pOrigDevice);

	template<class HackerDevice>
	void substantiate(HackerDevice *pHackerDevice, ID3D11Device1* pOrigDevice);

	void merge_blend_states(ID3D11BlendState *state, FLOAT blend_factor[4], UINT sample_mask, ID3D11Device *pOrigDevice);
	void merge_depth_stencil_states(ID3D11DepthStencilState *state, UINT stencil_ref, ID3D11Device* pOrigDevice);
	void merge_rasterizer_states(ID3D11RasterizerState *state, ID3D11Device* pOrigDevice);
	//void merge_rasterizer_states_dm(HackerRasterizerState *state, ID3D11RasterizerState **saved_state);

	void release_resources();
};

typedef std::unordered_map<std::wstring, class CustomShader> CustomShaders;
extern CustomShaders customShaders;

class RunCustomShaderCommand : public CommandListCommand {
public:
	CustomShader *custom_shader;

	RunCustomShaderCommand() :
		custom_shader(NULL)
	{}

	void run(CommandListState<HackerDevice, HackerContext>*) override;
	void run(CommandListState<HackerDeviceDirectMode, HackerContextDirectMode>*) override;
	bool noop(bool post, bool ignore_cto_pre, bool ignore_cto_post) override;

	template <class HackerDevice, class HackerContext>
	void _RunCustomShaderCommand(CommandListState<HackerDevice, HackerContext>* state);
};

class SkipCommand : public CommandListCommand {
public:
	wstring ini_section;

	SkipCommand(wstring section) :
		ini_section(section)
	{}

	void run(CommandListState<HackerDevice, HackerContext>*) override;
	void run(CommandListState<HackerDeviceDirectMode, HackerContextDirectMode>*) override;

	template <class HackerDevice, class HackerContext>
	void RunSkipCommand(CommandListState<HackerDevice, HackerContext>* state);
};

// Handling=abort aborts the current command list, and any command lists that
// called it. e.g. it can be used in conjunction with checktextureoverride = oD
// to abort command list execution if a specific depth target is in use.
class AbortCommand : public CommandListCommand {
public:
	wstring ini_section;

	AbortCommand(wstring section) :
		ini_section(section)
	{}

	void run(CommandListState<HackerDevice, HackerContext>*) override;
	void run(CommandListState<HackerDeviceDirectMode, HackerContextDirectMode>*) override;

	template <class HackerDevice, class HackerContext>
	void RunAbortCommand(CommandListState<HackerDevice, HackerContext>* state);
};


enum class CustomResourceType {
	INVALID,
	BUFFER,
	STRUCTURED_BUFFER,
	RAW_BUFFER,
	TEXTURE1D,
	TEXTURE2D,
	TEXTURE3D,
	CUBE,
};
static EnumName_t<const wchar_t *, CustomResourceType> CustomResourceTypeNames[] = {
	// Use the same names as HLSL here since they are what shaderhackers
	// will see in the shaders, even if some of these have no distinction
	// from our point of view, or are just a misc flag:
	{L"Buffer", CustomResourceType::BUFFER},
	{L"StructuredBuffer", CustomResourceType::STRUCTURED_BUFFER},
	{L"AppendStructuredBuffer", CustomResourceType::STRUCTURED_BUFFER},
	{L"ConsumeStructuredBuffer", CustomResourceType::STRUCTURED_BUFFER},
	{L"ByteAddressBuffer", CustomResourceType::RAW_BUFFER},
	{L"Texture1D", CustomResourceType::TEXTURE1D},
	{L"Texture2D", CustomResourceType::TEXTURE2D},
	{L"Texture3D", CustomResourceType::TEXTURE3D},
	{L"TextureCube", CustomResourceType::CUBE},
	// RW variants are identical to the above (it's the usage that counts):
	{L"RWBuffer", CustomResourceType::BUFFER},
	{L"RWStructuredBuffer", CustomResourceType::STRUCTURED_BUFFER},
	{L"RWByteAddressBuffer", CustomResourceType::RAW_BUFFER},
	{L"RWTexture1D", CustomResourceType::TEXTURE1D},
	{L"RWTexture2D", CustomResourceType::TEXTURE2D},
	{L"RWTexture3D", CustomResourceType::TEXTURE3D},

	{NULL, CustomResourceType::INVALID} // End of list marker
};
enum class CustomResourceMode {
	DEFAULT,
	AUTO,
	STEREO,
	MONO,
};
static EnumName_t<const wchar_t *, CustomResourceMode> CustomResourceModeNames[] = {
	{L"auto", CustomResourceMode::AUTO},
	{L"stereo", CustomResourceMode::STEREO},
	{L"mono", CustomResourceMode::MONO},
	{NULL, CustomResourceMode::DEFAULT} // End of list marker
};

// The bind flags are usually set automatically, but there are cases where
// these can be used to influence driver heuristics (e.g. a buffer that
// includes a render target or UAV bind flag may be stereoised), so we allow
// them to be set manually as well. If specified these will *replace* the bind
// flags 3DMigoto sets automatically - if you use these, you presumably know
// what you are doing. This enumeration is essentially the same as
// D3D11_BIND_FLAG, but this allows us to use parse_enum_option_string.
enum class CustomResourceBindFlags {
	INVALID         = 0x00000000,
	VERTEX_BUFFER   = 0x00000001,
	INDEX_BUFFER    = 0x00000002,
	CONSTANT_BUFFER = 0x00000004,
	SHADER_RESOURCE = 0x00000008,
	STREAM_OUTPUT   = 0x00000010,
	RENDER_TARGET   = 0x00000020,
	DEPTH_STENCIL   = 0x00000040,
	UNORDERED_ACCESS= 0x00000080,
	DECODER         = 0x00000200,
	VIDEO_ENCODER   = 0x00000400,
};
SENSIBLE_ENUM(CustomResourceBindFlags);
static EnumName_t<const wchar_t *, CustomResourceBindFlags> CustomResourceBindFlagNames[] = {
	{L"vertex_buffer", CustomResourceBindFlags::VERTEX_BUFFER},
	{L"index_buffer", CustomResourceBindFlags::INDEX_BUFFER},
	{L"constant_buffer", CustomResourceBindFlags::CONSTANT_BUFFER},
	{L"shader_resource", CustomResourceBindFlags::SHADER_RESOURCE},
	{L"stream_output", CustomResourceBindFlags::STREAM_OUTPUT},
	{L"render_target", CustomResourceBindFlags::RENDER_TARGET},
	{L"depth_stencil", CustomResourceBindFlags::DEPTH_STENCIL},
	{L"unordered_access", CustomResourceBindFlags::UNORDERED_ACCESS},
	{L"decoder", CustomResourceBindFlags::DECODER},
	{L"video_encoder", CustomResourceBindFlags::VIDEO_ENCODER},
	{NULL, CustomResourceBindFlags::INVALID} // End of list marker
};

// The ResourcePool holds a pool of cached resources for when a single copy
// operation or a custom resource may be copied to from multiple distinct
// incompatible resources (e.g. they may have differing sizes). This saves us
// from having to destroy the old cache and create a new one any time the game
// switches.
//
// The hash we are using is crc32c for the moment, which I think should (though
// I have not verified) produce distinct hashes for all distinct permutations
// of resource types and descriptions. We don't explicitly introduce any
// variations for different resource types, instead relying on the fact that
// the description size of each resource type is unique - and it would be
// highly unusual (though not forbidden) to mix different resource types in a
// single pool anyway.
typedef unordered_map<uint32_t, pair<ID3D11Resource*, ID3D11Device*>> ResourcePoolCache;
class ResourcePool
{
public:
	ResourcePoolCache cache;

	~ResourcePool();

	void emplace(uint32_t hash, ID3D11Resource *resource, ID3D11Device *device);
};
// Expression nodes that are evaluatable - nodes start off as non-evaluatable
// tokens and are later transformed into evaluatable operators and operands
// that inherit from this class.
class CommandListEvaluatable {
public:
	virtual ~CommandListEvaluatable() {}; // Because C++

	virtual float evaluate(CommandListState<HackerDevice, HackerContext>* state, HackerDevice* device = NULL) = 0;
	virtual float evaluate(CommandListState<HackerDeviceDirectMode, HackerContextDirectMode> *state, HackerDeviceDirectMode *device = NULL) = 0;
	virtual bool static_evaluate(float *ret, HackerDevice *device = NULL) = 0;
	virtual bool static_evaluate(float* ret, HackerDeviceDirectMode* device = NULL) = 0;
	virtual bool optimise(HackerDevice *device, std::shared_ptr<CommandListEvaluatable> *replacement) = 0;
	virtual bool optimise(HackerDeviceDirectMode* device, std::shared_ptr<CommandListEvaluatable>* replacement) = 0;
};
class CommandListExpression {
public:
	std::shared_ptr<CommandListEvaluatable> evaluatable;

	bool parse(const wstring *expression, const wstring *ini_namespace, CommandListScope *scope);
	template<class HackerDevice, class HackerContext>
	float evaluate(CommandListState<HackerDevice, HackerContext> *state, HackerDevice *device = NULL);
	template<class HackerDevice>
	bool static_evaluate(float *ret, HackerDevice *device = NULL);
	template<class HackerDevice>
	bool optimise(HackerDevice *device);
};
class CustomResource
{
public:
	wstring name;

	ID3D11Resource *resource;
	ResourcePool resource_pool;
	ID3D11Device *device;
	HackerDevice *hacker_device;
	ID3D11View *view;
	bool is_null;

	D3D11_BIND_FLAG bind_flags;
	D3D11_RESOURCE_MISC_FLAG misc_flags;

	UINT stride;
	UINT offset;
	UINT buf_size;
	DXGI_FORMAT format;

	int max_copies_per_frame;
	unsigned frame_no;
	int copies_this_frame;

	wstring filename;
	bool substantiated;

	// Used to override description when copying or synthesise resources
	// from scratch:
	CustomResourceType override_type;
	CustomResourceMode override_mode;
	CustomResourceBindFlags override_bind_flags;
	ResourceMiscFlags override_misc_flags;
	DXGI_FORMAT override_format;

	//integer overrides
	bool _override_width;
	bool _override_height;
	bool _override_depth;
	bool _override_mips;
	bool _override_array;
	bool _override_msaa;
	bool _override_msaa_quality;
	bool _override_byte_width;
	bool _override_stride;
	CommandListExpression override_width;
	CommandListExpression override_height;
	CommandListExpression override_depth;
	CommandListExpression override_mips;
	CommandListExpression override_array;
	CommandListExpression override_msaa;
	CommandListExpression override_msaa_quality;
	CommandListExpression override_byte_width;
	CommandListExpression override_stride;
	float width_multiply;
	float height_multiply;

	void *initial_data;
	size_t initial_data_size;

	const Geo11::File* file;

	CustomResource();
	~CustomResource();
	template<class HackerDevice, class HackerContext>
	void Substantiate(CommandListState< HackerDevice, HackerContext> *state, StereoHandle mStereoHandle, D3D11_BIND_FLAG bind_flags, D3D11_RESOURCE_MISC_FLAG misc_flags);
	bool OverrideSurfaceCreationMode(StereoHandle mStereoHandle, NVAPI_STEREO_SURFACECREATEMODE *orig_mode);
	template<class HackerDevice, class HackerContext>
	void OverrideBufferDesc(CommandListState<HackerDevice, HackerContext>*state, D3D11_BUFFER_DESC *desc);
	template<class HackerDevice, class HackerContext>
	void OverrideTexDesc(CommandListState<HackerDevice, HackerContext>*state, D3D11_TEXTURE1D_DESC *desc);
	template<class HackerDevice, class HackerContext>
	void OverrideTexDesc(CommandListState<HackerDevice, HackerContext>*state, D3D11_TEXTURE2D_DESC *desc);
	template<class HackerDevice, class HackerContext>
	void OverrideTexDesc(CommandListState<HackerDevice, HackerContext>*state, D3D11_TEXTURE3D_DESC *desc);
	template<class HackerDevice, class HackerContext>
	void OverrideOutOfBandInfo(CommandListState<HackerDevice, HackerContext>*state, DXGI_FORMAT *format, UINT *stride);
	void expire(ID3D11Device *mOrigDevice1, ID3D11DeviceContext *mOrigContext1);
	void expire(HackerDeviceDirectMode* mHackerDevice, ID3D11Device* mOrigDevice1, ID3D11DeviceContext* mOrigContext1);
private:
	template<class HackerDevice, class HackerContext>
	void LoadFromFile(CommandListState<HackerDevice, HackerContext>*state);
	template<class HackerDevice, class HackerContext>
	void LoadBufferFromFile(CommandListState<HackerDevice, HackerContext>*state);
	template<class HackerDevice, class HackerContext>
	void SubstantiateBuffer(CommandListState<HackerDevice, HackerContext>*state, void **buf, DWORD size);
	template<class HackerDevice, class HackerContext>
	void SubstantiateTexture1D(CommandListState<HackerDevice, HackerContext>*state);
	template<class HackerDevice, class HackerContext>
	void SubstantiateTexture2D(CommandListState<HackerDevice, HackerContext>*state);
	template<class HackerDevice, class HackerContext>
	void SubstantiateTexture3D(CommandListState<HackerDevice, HackerContext>*state);
};

typedef std::unordered_map<std::wstring, class CustomResource> CustomResources;
extern CustomResources customResources;

// Forward declaration since TextureOverride also contains a command list
struct TextureOverride;

enum class ResourceCopyTargetType {
	INVALID,
	EMPTY,
	CONSTANT_BUFFER,
	SHADER_RESOURCE,
	// TODO: SAMPLER, // Not really a resource, but might still be useful
	VERTEX_BUFFER,
	INDEX_BUFFER,
	STREAM_OUTPUT,
	RENDER_TARGET,
	DEPTH_STENCIL_TARGET,
	UNORDERED_ACCESS_VIEW,
	CUSTOM_RESOURCE,
	STEREO_PARAMS,
	INI_PARAMS,
	CURSOR_MASK,
	CURSOR_COLOR,
	THIS_RESOURCE, // For constant buffer analysis & render/depth target clearing
	SWAP_CHAIN, // Meaning depends on whether or not upscaling has run yet this frame
	REAL_SWAP_CHAIN, // need this for upscaling used with "r_bb"
	FAKE_SWAP_CHAIN, // need this for upscaling used with "f_bb"
	CPU, // For staging resources to the CPU, e.g. for auto-convergence
	DEPTH_BUFFER,
	SHADER_MATRIX,
	HUD_TEX
};

class ResourceCopyTarget {
public:
	ResourceCopyTargetType type;
	wchar_t shader_type;
	unsigned slot;
	CustomResource *custom_resource;
	bool forbid_view_cache;

	ResourceCopyTarget() :
		type(ResourceCopyTargetType::INVALID),
		shader_type(L'\0'),
		slot(0),
		custom_resource(NULL),
		forbid_view_cache(false)
	{}

	bool ParseTarget(const wchar_t *target, bool is_source, const wstring *ini_namespace);
	ID3D11Resource *GetResource(CommandListState<HackerDevice, HackerContext> *state,
			ID3D11View **view,
			UINT *stride,
			UINT *offset,
			DXGI_FORMAT *format,
			UINT *buf_size,
			ResourceCopyTarget *dst=NULL);
	ID3D11Resource* GetResource(CommandListState<HackerDeviceDirectMode, HackerContextDirectMode>* state,
		ID3D11View** view,
		UINT* stride,
		UINT* offset,
		DXGI_FORMAT* format,
		UINT* buf_size,
		ResourceCopyTarget* dst = NULL);
	template <class HackerDevice, class HackerContext>
	void SetResource(CommandListState<HackerDevice, HackerContext> *state,
			ID3D11Resource *res,
			ID3D11View *view,
			UINT stride,
			UINT offset,
			DXGI_FORMAT format,
			UINT buf_size);
	template <class HackerDevice, class HackerContext>
	void FindTextureOverrides(
			CommandListState<HackerDevice, HackerContext> *state,
			bool *resource_found,
			TextureOverrideMatches *matches);
	template <class HackerDevice, class HackerContext>
	D3D11_BIND_FLAG BindFlags(CommandListState<HackerDevice, HackerContext>*state, D3D11_RESOURCE_MISC_FLAG *misc_flags=NULL);
};

enum class ResourceCopyOptions {
	INVALID         = 0,
	COPY            = 0x00000001,
	REFERENCE       = 0x00000002,
	UNLESS_NULL     = 0x00000004,
	RESOLVE_MSAA    = 0x00000008,
	STEREO          = 0x00000010,
	MONO            = 0x00000020,
	STEREO2MONO     = 0x00000040,
	COPY_DESC       = 0x00000080,
	SET_VIEWPORT    = 0x00000100,
	NO_VIEW_CACHE   = 0x00000200,
	RAW_VIEW        = 0x00000400,

	COPY_MASK       = 0x000000c9, // Anything that implies a copy
	COPY_TYPE_MASK  = 0x000000cb, // Anything that implies a copy or a reference
	CREATEMODE_MASK = 0x00000070,
};
SENSIBLE_ENUM(ResourceCopyOptions);
static EnumName_t<wchar_t *, ResourceCopyOptions> ResourceCopyOptionNames[] = {
	{L"copy", ResourceCopyOptions::COPY},
	{L"ref", ResourceCopyOptions::REFERENCE},
	{L"reference", ResourceCopyOptions::REFERENCE},
	{L"copy_desc", ResourceCopyOptions::COPY_DESC},
	{L"copy_description", ResourceCopyOptions::COPY_DESC},
	{L"unless_null", ResourceCopyOptions::UNLESS_NULL},
	{L"stereo", ResourceCopyOptions::STEREO},
	{L"mono", ResourceCopyOptions::MONO},
	{L"stereo2mono", ResourceCopyOptions::STEREO2MONO},
	{L"set_viewport", ResourceCopyOptions::SET_VIEWPORT},
	{L"no_view_cache", ResourceCopyOptions::NO_VIEW_CACHE},
	{L"raw", ResourceCopyOptions::RAW_VIEW},

	// This one currently depends on device support for resolving the
	// given texture format (D3D11_FORMAT_SUPPORT_MULTISAMPLE_RESOLVE), and
	// currently has no fallback, so we can't rely on it - don't encourage
	// people to use it and don't document it. TODO: Implement a fallback
	// using a shader to resolve any unsupported formats.
	{L"resolve_msaa", ResourceCopyOptions::RESOLVE_MSAA},

	{NULL, ResourceCopyOptions::INVALID} // End of list marker
};
// TODO: Add support for more behaviour modifiers, here's a few ideas
// off the top of my head - I don't intend to implement all these
// unless we have a proven need for them or maybe if they are trivial
// and have real potential to be useful later. For now they are just
// food for thought:
//
// view_format= - override DXGI Format when creating a view
// if_dest_is_null - only perform the operation if the destination is not currently assigned
// if_dest_is_compatible - only perform the operation if the destination exists, and is compatible with the source
// if_dest_is_null_or_incompatible - only perform the operation if the destination is not currently assigned, or is incompatible
// copy_subresource_region=... - Use copy_subresource_region instead of copy_resource
// mip_map, array, etc. - create a view that exposes only part of the resource
// overwrite - instead of creating a new resource for a copy operation, overwrite the resource already assigned to the destination (if it exists and is compatible)


class ResourceCopyOperation : public CommandListCommand {
public:
	ResourceCopyTarget src;
	ResourceCopyTarget dst;
	ResourceCopyOptions options;

	ID3D11Resource *cached_resource;
	ResourcePool resource_pool;
	ID3D11View *cached_view;

	// Additional intermediate resources required for certain operations
	// (TODO: add alternate cache in CustomResource to cut down on extra
	// copies when copying to a single resource from many sources)
	ID3D11Resource *stereo2mono_intermediate;

	ResourceCopyOperation();
	~ResourceCopyOperation();

	void run(CommandListState<HackerDevice, HackerContext>*) override;
	void run(CommandListState<HackerDeviceDirectMode, HackerContextDirectMode>*) override;

	template <class HackerDevice, class HackerContext>
	void RunResourceCopyOperation(CommandListState<HackerDevice, HackerContext>* state);
};

class ResourceStagingOperation : public ResourceCopyOperation {
public:
	bool staging;

	ResourceStagingOperation();
	template <class HackerDevice, class HackerContext>
	HRESULT map(CommandListState<HackerDevice, HackerContext> *state, D3D11_MAPPED_SUBRESOURCE *map);
	template <class HackerDevice, class HackerContext>
	void unmap(CommandListState<HackerDevice, HackerContext> *state);
};

class CommandListToken {
public:
	wstring token;
	size_t token_pos;

	CommandListToken(size_t token_pos, wstring token=L"") :
		token_pos(token_pos), token(token)
	{}
	virtual ~CommandListToken() {}; // Because C++
};

// Indicates that this node can be used as an operand, checked when
// transforming operators to bind adjacent operands. Includes groups of syntax
// that as a whole could be an operand, such as everything between parenthesis,
// and even (transformed) operators. Essentially, everything that is or will
// eventually become evaluatable
class CommandListOperandBase {
public:
};

// Indicates this node requires finalisation - replaces syntax parsing trees
// with evaluatable operands and operators
class CommandListFinalisable {
public:
	virtual std::shared_ptr<CommandListEvaluatable> finalise() = 0;
};

// Signifies that a node contains other syntax trees that can be walked over.
// Keeping things simple by just returning a vector of contained syntax trees
// that the caller can iterate over - note that this vector will not iterate
// over all the tokens in those syntax trees, just the trees themselves.
// Alternatives are implementing our own iterator, or the visitor pattern.
class CommandListWalkable {
public:
	typedef std::vector<std::shared_ptr<CommandListWalkable>> Walk;
	virtual Walk walk() = 0;
};

class CommandListSyntaxTree :
	public CommandListToken,
	public CommandListOperandBase,
	public CommandListFinalisable,
	public CommandListWalkable {
public:
	typedef std::vector<std::shared_ptr<CommandListToken>> Tokens;
	Tokens tokens;

	CommandListSyntaxTree(size_t token_pos) :
		CommandListToken(token_pos)
	{}
	std::shared_ptr<CommandListEvaluatable> finalise() override;
	Walk walk() override;
};

// Placeholder for operator tokens from the tokenisation stage. These will all
// be transformed into proper operators later in the expression parsing, and
// there should be none left in the final tree.
class CommandListOperatorToken : public CommandListToken {
public:
	CommandListOperatorToken(size_t token_pos, wstring token=L"") :
		CommandListToken(token_pos, token)
	{}
};

// Base class for operators. Subclass this and provide a static pattern and
// concrete evaluate function to implement an operator, then use the factory
// template below to transform matching operator tokens into these.
class CommandListOperator :
	public CommandListOperatorToken,
	public CommandListEvaluatable,
	public CommandListFinalisable,
	public CommandListOperandBase,
	public CommandListWalkable {
public:
	std::shared_ptr<CommandListToken> lhs_tree;
	std::shared_ptr<CommandListToken> rhs_tree;
	std::shared_ptr<CommandListEvaluatable> lhs;
	std::shared_ptr<CommandListEvaluatable> rhs;

	CommandListOperator(
			std::shared_ptr<CommandListToken> lhs,
			CommandListOperatorToken &t,
			std::shared_ptr<CommandListToken> rhs
		) : CommandListOperatorToken(t), lhs_tree(lhs), rhs_tree(rhs)
	{}

	std::shared_ptr<CommandListEvaluatable> finalise() override;
	float evaluate(CommandListState<HackerDevice, HackerContext> *state, HackerDevice *device=NULL) override;
	float evaluate(CommandListState<HackerDeviceDirectMode, HackerContextDirectMode>* state, HackerDeviceDirectMode* device = NULL) override;
	bool static_evaluate(float *ret, HackerDevice *device=NULL) override;
	bool static_evaluate(float* ret, HackerDeviceDirectMode* device = NULL) override;
	bool optimise(HackerDevice *device, std::shared_ptr<CommandListEvaluatable> *replacement) override;
	bool optimise(HackerDeviceDirectMode* device, std::shared_ptr<CommandListEvaluatable>* replacement) override;
	Walk walk() override;

	static const wchar_t* pattern() { return L"<IMPLEMENT ME>"; }
	virtual float evaluate(float lhs, float rhs) = 0;

	template<class HackerDevice, class HackerContext>
	float _evaluate(CommandListState<HackerDevice, HackerContext>* state, HackerDevice* device);

	template<class HackerDevice>
	float _static_evaluate(float* ret, HackerDevice* device);
	template<class HackerDevice>
	bool _optimise(HackerDevice* device, std::shared_ptr<CommandListEvaluatable>* replacement);
};

// Abstract base factory class for defining operators. Statically instantiate
// the template below for each implemented operator.
class CommandListOperatorFactoryBase {
public:
	virtual const wchar_t* pattern() = 0;
	virtual std::shared_ptr<CommandListOperator> create(
			std::shared_ptr<CommandListToken> lhs,
			CommandListOperatorToken &t,
			std::shared_ptr<CommandListToken> rhs) = 0;
};

// Template factory class for defining operators. Statically instantiate this
// and pass it in a list to transform_operators to transform all matching
// operator tokens in the syntax tree into fully fledged operators
template <class T>
class CommandListOperatorFactory : public CommandListOperatorFactoryBase {
public:
	const wchar_t* pattern() override {
		return T::pattern();
	}

	std::shared_ptr<CommandListOperator> create(
			std::shared_ptr<CommandListToken> lhs,
			CommandListOperatorToken &t,
			std::shared_ptr<CommandListToken> rhs) override
	{
		return std::make_shared<T>(lhs, t, rhs);
	}
};

enum class ParamOverrideType {
	INVALID,
	VALUE,
	INI_PARAM,
	VARIABLE,
	RT_WIDTH,
	RT_HEIGHT,
	RES_WIDTH,
	RES_HEIGHT,
	WINDOW_WIDTH,
	WINDOW_HEIGHT,
	TEXTURE,	// Needs shader type and slot number specified in
	SHADER,		// [ShaderOverride]. [TextureOverride] sections can
			// specify filter_index=N to define the value passed in
			// here. Special values for no [TextureOverride]
			// section = 0.0, or [TextureOverride] with no
			// filter_index = 1.0
	VERTEX_COUNT,
	INDEX_COUNT,
	INSTANCE_COUNT,
	FIRST_VERTEX,
	FIRST_INDEX,
	FIRST_INSTANCE,
	THREAD_GROUP_COUNT_X,
	THREAD_GROUP_COUNT_Y,
	THREAD_GROUP_COUNT_Z,
	INDIRECT_OFFSET,
	DRAW_TYPE,
	CURSOR_VISIBLE,
	CURSOR_SCREEN_X, // Cursor in screen coordinates in pixels
	CURSOR_SCREEN_Y,
	CURSOR_WINDOW_X, // Cursor in window client area coordinates in pixels
	CURSOR_WINDOW_Y,
	CURSOR_X,        // Cursor position scaled so that client area is the range [0:1]
	CURSOR_Y,
	CURSOR_HOTSPOT_X,
	CURSOR_HOTSPOT_Y,
	TIME,
	SCISSOR_LEFT,   // May have an optional scissor rectangle index
	SCISSOR_TOP,    // specified, which is parsed in code, or not -
	SCISSOR_RIGHT,  // in which case it will match the keyword list
	SCISSOR_BOTTOM,
	RAW_SEPARATION, // These get the values as they are right now -
	EYE_SEPARATION, // StereoParams is only updated at the start of each
	CONVERGENCE,    // frame. Intended for use if the convergence may have
	PREV_FINAL_SEPARATION,
	PREV_CONVERGENCE,
	STEREO_ACTIVE,	// been changed during the frame (e.g. if staged from
	STEREO_AVAILABLE,// the GPU and it is unknown whether the operation has
			// completed). Comparing these immediately before and
			// after present can be useful to determine if the user
			// is currently adjusting them, which is used for the
			// auto-convergence in Life is Strange: Before the
			// Storm to convert user convergence adjustments into
			// equivalent popout adjustments. stereo_active is used
			// for auto-convergence to remember if stereo was
			// enabled last frame, since it cannot note this itself
			// because if stereo was disabled it would not have run
			// in both eyes to be able to update its state buffer.
	SLI,
	HUNTING,
	FRAME_ANALYSIS,
	EFFECTIVE_DPI, // For calculating UI scaling factor on 4K+. Note not the same thing as raw DPI.
	//dm specific stuff
	DEPTH_BUFFER_FUNC,
	NEAREST_W,
	AUTOCONVERGENCE_ENABLED,
	NEAREST_W_ENABLED,
	//HUD_DEPTH_MAX_OFFSET_IN, 
//	HUD_DEPTH,
	SHADER_MATRIX_DP4,
	DIRECT_MODE,
	OSD_DEPTH_BASE,
	OSD_DEPTH_MIN,
	OSD_DEPTH_MAX,
	OSD_POPOUT_BASE,
	OSD_POPOUT_MIN,
	OSD_POPOUT_MAX,
	ACTUAL_POPOUT_BIAS,
	ACTUAL_CONVERGENCE,
	/*DM_MIN_CONVERGENCE,
	DM_MAX_CONVERGENCE_SOFT,
	DM_MAX_CONVERGENCE_HARD,
	DM_POPOUT_BIAS,
	DM_SLOW_CONVERGENCE_RATE,
	DM_SLOW_CONVERGENCE_THRESHOLD_NEAR,
	DM_SLOW_CONVERGENCE_THRESHOLD_FAR,
	DM_INSTANT_CONVERGENCE_THRESHOLD,
	DM_ANTI_JUDDER_THRESHOLD,
	DM_AUTO_CONVERGENCE,

	DM_STATIC_HUD_DEPTH,
	DM_AUTO_HUD_DEPTH,
	DM_AUTO_HUD_OFFSET_SLOW_RATE,
	DM_AUTO_HUD_OFFSET_SLOW_THRESHOLD_NEAR,
	DM_AUTO_HUD_OFFSET_SLOW_THRESHOLD_FAR,
	DM_AUTO_HUD_OFFSET_MIN,
	DM_AUTO_HUD_OFFSET_MAX,
	DM_AUTO_HUD_OFFSET_INSTANT_THRESHOLD*/

	//,
	//HUD_DEPTH_OVERRIDE
};
static EnumName_t<const wchar_t *, ParamOverrideType> ParamOverrideTypeNames[] = {
	{L"rt_width", ParamOverrideType::RT_WIDTH},
	{L"rt_height", ParamOverrideType::RT_HEIGHT},
	{L"res_width", ParamOverrideType::RES_WIDTH},
	{L"res_height", ParamOverrideType::RES_HEIGHT},
	{L"window_width", ParamOverrideType::WINDOW_WIDTH},
	{L"window_height", ParamOverrideType::WINDOW_HEIGHT},
	{L"vertex_count", ParamOverrideType::VERTEX_COUNT},
	{L"index_count", ParamOverrideType::INDEX_COUNT},
	{L"instance_count", ParamOverrideType::INSTANCE_COUNT},
	{L"first_vertex", ParamOverrideType::FIRST_VERTEX},
	{L"first_index", ParamOverrideType::FIRST_INDEX},
	{L"first_instance", ParamOverrideType::FIRST_INSTANCE},
	{L"thread_group_count_x", ParamOverrideType::THREAD_GROUP_COUNT_X},
	{L"thread_group_count_y", ParamOverrideType::THREAD_GROUP_COUNT_Y},
	{L"thread_group_count_z", ParamOverrideType::THREAD_GROUP_COUNT_Z},
	{L"indirect_offset", ParamOverrideType::INDIRECT_OFFSET},
	{L"draw_type", ParamOverrideType::DRAW_TYPE},
	{L"cursor_showing", ParamOverrideType::CURSOR_VISIBLE},
	{L"cursor_screen_x", ParamOverrideType::CURSOR_SCREEN_X},
	{L"cursor_screen_y", ParamOverrideType::CURSOR_SCREEN_Y},
	{L"cursor_window_x", ParamOverrideType::CURSOR_WINDOW_X},
	{L"cursor_window_y", ParamOverrideType::CURSOR_WINDOW_Y},
	{L"cursor_x", ParamOverrideType::CURSOR_X},
	{L"cursor_y", ParamOverrideType::CURSOR_Y},
	{L"cursor_hotspot_x", ParamOverrideType::CURSOR_HOTSPOT_X},
	{L"cursor_hotspot_y", ParamOverrideType::CURSOR_HOTSPOT_Y},
	{L"time", ParamOverrideType::TIME},
	{L"scissor_left", ParamOverrideType::SCISSOR_LEFT},
	{L"scissor_top", ParamOverrideType::SCISSOR_TOP},
	{L"scissor_right", ParamOverrideType::SCISSOR_RIGHT},
	{L"scissor_bottom", ParamOverrideType::SCISSOR_BOTTOM},
	{L"separation", ParamOverrideType::RAW_SEPARATION},
	{L"dm_separation", ParamOverrideType::RAW_SEPARATION},
	{L"raw_separation", ParamOverrideType::RAW_SEPARATION},
	{L"eye_separation", ParamOverrideType::EYE_SEPARATION},
	{L"convergence", ParamOverrideType::CONVERGENCE},
	{L"dm_convergence", ParamOverrideType::CONVERGENCE},
	{L"prev_final_separation", ParamOverrideType::PREV_FINAL_SEPARATION},
	{L"prev_convergence", ParamOverrideType::PREV_CONVERGENCE},
	{L"stereo_active", ParamOverrideType::STEREO_ACTIVE},
	{L"stereo_available", ParamOverrideType::STEREO_AVAILABLE},
	{L"sli", ParamOverrideType::SLI},
	{L"hunting", ParamOverrideType::HUNTING},
	{L"frame_analysis", ParamOverrideType::FRAME_ANALYSIS},
	{L"effective_dpi", ParamOverrideType::EFFECTIVE_DPI},
	{L"depth_buffer_func", ParamOverrideType::DEPTH_BUFFER_FUNC},
	{L"nearest_w", ParamOverrideType::NEAREST_W},
	{L"autoconvergence_enabled", ParamOverrideType::AUTOCONVERGENCE_ENABLED},
	{L"nearest_w_enabled", ParamOverrideType::NEAREST_W_ENABLED},
	//{L"hud_depth_max_offset_in", ParamOverrideType::HUD_DEPTH_MAX_OFFSET_IN},
	//{L"hud_depth", ParamOverrideType::HUD_DEPTH},
	{L"shader_matrix_dp4", ParamOverrideType::SHADER_MATRIX_DP4},
	{L"direct_mode", ParamOverrideType::DIRECT_MODE},
	{L"osd_depth_base", ParamOverrideType::OSD_DEPTH_BASE},
	{L"osd_depth_min", ParamOverrideType::OSD_DEPTH_MIN},
	{L"osd_depth_max", ParamOverrideType::OSD_DEPTH_MAX},
	{L"osd_popout_base", ParamOverrideType::OSD_POPOUT_BASE},
	{L"osd_popout_min", ParamOverrideType::OSD_POPOUT_MIN},
	{L"osd_popout_max", ParamOverrideType::OSD_POPOUT_MAX},
	{L"actual_popout_bias", ParamOverrideType::ACTUAL_POPOUT_BIAS},
	{L"actual_convergence", ParamOverrideType::ACTUAL_CONVERGENCE},
	//{L"dm_min_convergence", ParamOverrideType::DM_MIN_CONVERGENCE },
	//{L"dm_max_convergence_soft", ParamOverrideType::DM_MAX_CONVERGENCE_SOFT },
	//{L"dm_max_convergence_hard", ParamOverrideType::DM_MAX_CONVERGENCE_HARD },
	//{L"dm_popout_bias", ParamOverrideType::DM_POPOUT_BIAS },
	//{L"dm_slow_convergence_rate", ParamOverrideType::DM_SLOW_CONVERGENCE_RATE },
	//{L"dm_slow_convergence_threshold_near", ParamOverrideType::DM_SLOW_CONVERGENCE_THRESHOLD_NEAR },
	//{L"dm_slow_convergence_threshold_far", ParamOverrideType::DM_SLOW_CONVERGENCE_THRESHOLD_FAR },
	//{L"dm_instant_convergence_threshold", ParamOverrideType::DM_INSTANT_CONVERGENCE_THRESHOLD },
	//{L"dm_anti_judder_threshold", ParamOverrideType::DM_ANTI_JUDDER_THRESHOLD },
	//{L"dm_auto_convergence", ParamOverrideType::DM_AUTO_CONVERGENCE },

	//{L"dm_static_hud_depth", ParamOverrideType::DM_STATIC_HUD_DEPTH },
	//{L"dm_auto_hud_depth", ParamOverrideType::DM_AUTO_HUD_DEPTH },
	//{L"dm_auto_hud_offset_slow_rate", ParamOverrideType::DM_AUTO_HUD_OFFSET_SLOW_RATE },
	//{L"dm_auto_hud_offset_slow_threshold_near", ParamOverrideType::DM_AUTO_HUD_OFFSET_SLOW_THRESHOLD_NEAR },
	//{L"dm_auto_hud_offset_slow_threshold_far", ParamOverrideType::DM_AUTO_HUD_OFFSET_SLOW_THRESHOLD_FAR },
	//{L"dm_auto_hud_offset_min", ParamOverrideType::DM_AUTO_HUD_OFFSET_MIN },
	//{L"dm_auto_hud_offset_max", ParamOverrideType::DM_AUTO_HUD_OFFSET_MAX },
	//{L"dm_auto_hud_offset_instant_threshold", ParamOverrideType::DM_AUTO_HUD_OFFSET_INSTANT_THRESHOLD },

	{NULL, ParamOverrideType::INVALID} // End of list marker
};
class CommandListOperand :
	public CommandListToken,
	public CommandListOperandBase,
	public CommandListEvaluatable {
	template <class HackerDevice, class HackerContext>
	float process_texture_filter(CommandListState<HackerDevice, HackerContext>*);
	template <class HackerDevice, class HackerContext>
	float process_shader_filter(CommandListState<HackerDevice, HackerContext>*);
public:
	// TODO: Break up into separate classes for each operand type
	ParamOverrideType type;
	float val;

	// For INI_PARAM type:
	float DirectX::XMFLOAT4::*param_component;
	int param_idx;

	// For VARIABLE type:
	float *var_ftarget;
	//Variable* var_target;

	// For texture filters:
	ResourceCopyTarget texture_filter_target;
	wchar_t shader_filter_target;

	// For scissor rectangle:
	unsigned scissor;

	CommandListOperand(size_t pos, wstring token=L"") :
		CommandListToken(pos, token),
		type(ParamOverrideType::INVALID),
		val(FLT_MAX),
		param_component(NULL),
		param_idx(0),
		var_ftarget(NULL),
		scissor(0)
	{}

	//float EvaluateCommandListOperand(CommandListState<HackerDevice, HackerContext>* state, HackerDevice* device);
	//float EvaluateCommandListOperand(CommandListState<HackerDeviceDirectMode, HackerContextDirectMode>* state, HackerDeviceDirectMode* device);

	bool parse(const wstring *operand, const wstring *ini_namespace, CommandListScope *scope);
	float evaluate(CommandListState<HackerDevice, HackerContext> *state, HackerDevice *device=NULL) override;
	float evaluate(CommandListState<HackerDeviceDirectMode, HackerContextDirectMode>* state, HackerDeviceDirectMode* device = NULL) override;
	bool static_evaluate(float *ret, HackerDevice *device=NULL) override;
	bool static_evaluate(float* ret, HackerDeviceDirectMode* device = NULL) override;
	bool optimise(HackerDevice *device, std::shared_ptr<CommandListEvaluatable> *replacement) override;
	bool optimise(HackerDeviceDirectMode* device, std::shared_ptr<CommandListEvaluatable>* replacement) override;
	template <class HackerDevice>
	bool _optimise(HackerDevice* device, std::shared_ptr<CommandListEvaluatable>* replacement);
};

class AssignmentCommand : public CommandListCommand {
public:
	CommandListExpression expression;

	bool optimise(HackerDevice *device) override;
	bool optimise(HackerDeviceDirectMode* device) override;
};

class ParamOverride : public AssignmentCommand {
public:
	int param_idx;
	float DirectX::XMFLOAT4::*param_component;

	ParamOverride() :
		param_idx(-1),
		param_component(NULL)
	{}

	void run(CommandListState<HackerDevice, HackerContext>*) override;
	void run(CommandListState<HackerDeviceDirectMode, HackerContextDirectMode>*) override;

	template<class HackerDevice, class HackerContext>
	void RunParamOverride(CommandListState<HackerDevice, HackerContext>* state);

	void _RunParamOverride(CommandListState<HackerDevice, HackerContext>* state);
	void _RunParamOverride(CommandListState<HackerDeviceDirectMode, HackerContextDirectMode>* state);
};

class VariableAssignment : public AssignmentCommand {
public:
	Variable *var;

	VariableAssignment() :
		var(NULL)
	{}

	void run(CommandListState<HackerDevice, HackerContext>*) override;
	void run(CommandListState<HackerDeviceDirectMode, HackerContextDirectMode>*) override;

	template<class HackerDevice, class HackerContext>
	void RunVariableAssignment(CommandListState<HackerDevice, HackerContext>* state);
};
struct DynamicKey;
class DynamicKeyAssignment : public CommandListCommand {
public:
	DynamicKey* key;
	std::wstring value;

	DynamicKeyAssignment() :
		key(NULL), 
		value(L"")
	{}

	void run(CommandListState<HackerDevice, HackerContext>*) override;
	void run(CommandListState<HackerDeviceDirectMode, HackerContextDirectMode>*) override;

	template<class HackerDevice, class HackerContext>
	void RunDynamicKeyAssignment(CommandListState<HackerDevice, HackerContext>* state);
};
class StagedResourceEvaluatable : public CommandListEvaluatable
{
public:
	StagedResourceEvaluatable(float *val) : val(val) {};
	float *val;
	float evaluate(CommandListState<HackerDevice, HackerContext> *state, HackerDevice *device = NULL) override;
	float evaluate(CommandListState<HackerDeviceDirectMode, HackerContextDirectMode>* state, HackerDeviceDirectMode* device = NULL) override;
	bool static_evaluate(float *ret, HackerDevice *device = NULL) override;
	bool static_evaluate(float* ret, HackerDeviceDirectMode* device = NULL) override;
	bool optimise(HackerDevice *device, std::shared_ptr<CommandListEvaluatable> *replacement) override;
	bool optimise(HackerDeviceDirectMode* device, std::shared_ptr<CommandListEvaluatable>* replacement) override;

};
class StagedResourceAssignment 
{
public:
	std::shared_ptr<AssignmentCommand> assignment;
	float fval;
	template <class HackerDevice, class HackerContext>
	void assign(CommandListState<HackerDevice, HackerContext> *state, float val);
};
class StagedResourceAssignments : public CommandListCommand {
public:
	unsigned offset;
	std::vector<std::shared_ptr<StagedResourceAssignment>> assignments;
	ResourceStagingOperation staging_op;
	StagedResourceAssignments() :
		assignments(std::vector<std::shared_ptr<StagedResourceAssignment>>()),
		offset(0)
	{}

	void run(CommandListState<HackerDevice, HackerContext>*) override;
	void run(CommandListState<HackerDeviceDirectMode, HackerContextDirectMode>*) override;

	template<class HackerDevice, class HackerContext>
	void RunStagedResourceAssignments(CommandListState<HackerDevice, HackerContext>* state);
};

class IfCommand : public CommandListCommand {
public:
	CommandListExpression expression;
	bool pre_finalised, post_finalised;
	bool has_nested_else_if;
	wstring section;

	// Commands cannot statically contain command lists, because the
	// command may be optimised out and the command list freed while we are
	// still in the middle of optimisations. These are dynamically
	// allocated, and also stored in a second data structure until
	// optimisations are complete
	std::shared_ptr<CommandList> true_commands_pre;
	std::shared_ptr<CommandList> true_commands_post;
	std::shared_ptr<CommandList> false_commands_pre;
	std::shared_ptr<CommandList> false_commands_post;

	IfCommand(const wchar_t *section);

	void run(CommandListState<HackerDevice, HackerContext>*) override;
	void run(CommandListState<HackerDeviceDirectMode, HackerContextDirectMode>*) override;
	bool optimise(HackerDevice *device) override;
	bool optimise(HackerDeviceDirectMode* device) override;
	bool noop(bool post, bool ignore_cto_pre, bool ignore_cto_post) override;

	template <class HackerDevice, class HackerContext>
	void RunIfCommand(CommandListState<HackerDevice, HackerContext>* state);
};

class ElseIfCommand : public IfCommand {
public:
	ElseIfCommand(const wchar_t *section) :
		IfCommand(section)
	{}
};

class CommandPlaceholder : public CommandListCommand {
public:
	void run(CommandListState<HackerDevice, HackerContext>*) override;
	void run(CommandListState<HackerDeviceDirectMode, HackerContextDirectMode>*) override;
	bool noop(bool post, bool ignore_cto_pre, bool ignore_cto_post) override;
};
class ElsePlaceholder : public CommandPlaceholder {
};

class CheckTextureOverrideCommand : public CommandListCommand {
public:
	// For processing command lists in TextureOverride sections:
	ResourceCopyTarget target;
	bool run_pre_and_post_together;

	CheckTextureOverrideCommand() :
		run_pre_and_post_together(false)
	{}

	void run(CommandListState<HackerDevice, HackerContext>*) override;
	void run(CommandListState<HackerDeviceDirectMode, HackerContextDirectMode>*) override;
	bool noop(bool post, bool ignore_cto_pre, bool ignore_cto_post) override;

	template <class HackerDevice, class HackerContext>
	void RunCheckTextureOverrideCommand(CommandListState<HackerDevice, HackerContext>* state);
};

enum class DrawCommandType {
	INVALID,
	DRAW,
	DRAW_AUTO,
	DRAW_INDEXED,
	DRAW_INDEXED_INSTANCED,
	DRAW_INDEXED_INSTANCED_INDIRECT,
	DRAW_INSTANCED,
	DRAW_INSTANCED_INDIRECT,
	DISPATCH,
	DISPATCH_INDIRECT,

	// 3DMigoto special draw commands:
	FROM_CALLER,
	AUTO_INDEX_COUNT,
	AUTO_INDEX_INSTANCE_COUNT,
};

class DrawCommand : public CommandListCommand {
public:
	wstring ini_section;
	DrawCommandType type;

	CommandListExpression args[5];
	ResourceCopyTarget indirect_buffer;

	DrawCommand::DrawCommand() :
		type(DrawCommandType::INVALID)
	{}
	template <class HackerDevice, class HackerContext>
	void do_indirect_draw_call(CommandListState<HackerDevice, HackerContext> *state, char *name,
		void (__stdcall ID3D11DeviceContext::*IndirectDrawCall)(THIS_
		ID3D11Buffer *pBufferForArgs,
		UINT AlignedByteOffsetForArgs));
	template <class HackerDevice, class HackerContext>
	inline void eval_args(int nargs, INT result[5], CommandListState<HackerDevice, HackerContext>*state);
	void run(CommandListState<HackerDevice, HackerContext>*) override;
	void run(CommandListState<HackerDeviceDirectMode, HackerContextDirectMode>*) override;

	template <class HackerDevice, class HackerContext>
	void RunDrawCommand(CommandListState<HackerDevice, HackerContext>* state);
};

class ClearViewCommand : public CommandListCommand {
public:
	ResourceCopyTarget target;

	FLOAT dsv_depth;
	UINT8 dsv_stencil;

	// If neither "depth" or "stencil" are specified, both will be used:
	bool clear_depth;
	bool clear_stencil;

	// fval is used for RTV colours and UAVs when clearing them with
	// floating point values. uval is used for UAVs if nothing looked like
	// a float.
	FLOAT fval[4];
	UINT uval[4];
	bool clear_uav_uint;

	ClearViewCommand();
	template <class HackerDevice, class HackerContext>
	ID3D11View* create_best_view(ID3D11Resource *resource,
		CommandListState<HackerDevice, HackerContext>*state, UINT stride,
		UINT offset, DXGI_FORMAT format, UINT buf_src_size);
	template <class HackerDevice, class HackerContext>
	void clear_unknown_view(ID3D11View*, CommandListState<HackerDevice, HackerContext>*state);

	void run(CommandListState<HackerDevice, HackerContext>*) override;
	void run(CommandListState<HackerDeviceDirectMode, HackerContextDirectMode>*) override;

	template<class HackerDevice, class HackerContext>
	void RunClearViewCommand(CommandListState<HackerDevice, HackerContext>* state);
};

class ResetPerFrameLimitsCommand : public CommandListCommand {
public:
	CustomShader *shader;
	CustomResource *resource;

	ResetPerFrameLimitsCommand() :
		shader(NULL),
		resource(NULL)
	{}

	void run(CommandListState<HackerDevice, HackerContext>*) override;
	void run(CommandListState<HackerDeviceDirectMode, HackerContextDirectMode>*) override;

	template <class HackerDevice, class HackerContext>
	void RunResetPerFrameLimitsCommand(CommandListState<HackerDevice, HackerContext>* state);
};

class PerDrawStereoOverrideCommand : public CommandListCommand {
public:
	CommandListExpression expression;
	float val;
	float saved;
	bool restore_on_post;
	bool did_set_value_on_pre;
	bool staging_type;
	ResourceStagingOperation staging_op;
	bool persist;

	PerDrawStereoOverrideCommand(bool restore_on_post, bool persist);

	void run(CommandListState<HackerDevice, HackerContext>*) override;
	void run(CommandListState<HackerDeviceDirectMode, HackerContextDirectMode>*) override;
	bool optimise(HackerDevice *device) override;
	bool optimise(HackerDeviceDirectMode* device) override;
	bool noop(bool post, bool ignore_cto_pre, bool ignore_cto_post) override;
	template <class HackerDevice, class HackerContext>
	bool update_val(CommandListState<HackerDevice, HackerContext>*state);

	virtual const char* stereo_param_name() = 0;
	virtual float get_stereo_value(CommandListState<HackerDevice, HackerContext>*) = 0;
	virtual float get_stereo_value(CommandListState<HackerDeviceDirectMode, HackerContextDirectMode>*) = 0;
	virtual void set_stereo_value(CommandListState<HackerDevice, HackerContext>*, float val) = 0;
	virtual void set_stereo_value(CommandListState<HackerDeviceDirectMode, HackerContextDirectMode>*, float val) = 0;

	template <class HackerDevice, class HackerContext>
	void RunPerDrawStereoOverrideCommand(CommandListState<HackerDevice, HackerContext>* state);
};
class PerDrawSeparationOverrideCommand : public PerDrawStereoOverrideCommand
{
public:
	PerDrawSeparationOverrideCommand(bool restore_on_post, bool persist) :
		PerDrawStereoOverrideCommand(restore_on_post, persist)
	{}

	const char* stereo_param_name() override { return "separation"; }
	float get_stereo_value(CommandListState<HackerDevice, HackerContext>*) override;
	float get_stereo_value(CommandListState<HackerDeviceDirectMode, HackerContextDirectMode>*) override;
	void set_stereo_value(CommandListState<HackerDevice, HackerContext>*, float val) override;
	void set_stereo_value(CommandListState<HackerDeviceDirectMode, HackerContextDirectMode>*, float val) override;
};
class PerDrawConvergenceOverrideCommand : public PerDrawStereoOverrideCommand
{
public:
	PerDrawConvergenceOverrideCommand(bool restore_on_post, bool persist) :
		PerDrawStereoOverrideCommand(restore_on_post, persist)
	{}

	const char* stereo_param_name() override { return "convergence"; }
	float get_stereo_value(CommandListState<HackerDevice, HackerContext>*) override;
	float get_stereo_value(CommandListState<HackerDeviceDirectMode, HackerContextDirectMode>*) override;
	void set_stereo_value(CommandListState<HackerDevice, HackerContext>*, float val) override;
	void set_stereo_value(CommandListState<HackerDeviceDirectMode, HackerContextDirectMode>*, float val) override;
};

class DirectModeSetActiveEyeCommand : public CommandListCommand {
public:
	NV_STEREO_ACTIVE_EYE eye;

	void run(CommandListState<HackerDevice, HackerContext>*) override;
	void run(CommandListState<HackerDeviceDirectMode, HackerContextDirectMode>*) override;
	bool noop(bool post, bool ignore_cto_pre, bool ignore_cto_post) override;

	template <class HackerDevice, class HackerContext>
	void RunDirectModeSetActiveEyeCommand(CommandListState<HackerDevice, HackerContext>* state);
};
//class DirectModeHudDepthOverride : public CommandListCommand {
//public:
//	CommandListExpression expression;
//
//	void run(CommandListState*) override;
//	bool noop(bool post, bool ignore_cto_pre, bool ignore_cto_post) override;
//};
class FrameAnalysisChangeOptionsCommand : public CommandListCommand {
public:
	FrameAnalysisOptions analyse_options;

	FrameAnalysisChangeOptionsCommand(wstring *val);

	void run(CommandListState<HackerDevice, HackerContext>*) override;
	void run(CommandListState<HackerDeviceDirectMode, HackerContextDirectMode>*) override;
	bool noop(bool post, bool ignore_cto_pre, bool ignore_cto_post) override;

	template <class HackerDevice, class HackerContext>
	void RunFrameAnalysisChangeOptionsCommand(CommandListState<HackerDevice, HackerContext>* state);
};

class FrameAnalysisDumpCommand : public CommandListCommand {
public:
	ResourceCopyTarget target;
	wstring target_name;
	FrameAnalysisOptions analyse_options;

	void run(CommandListState<HackerDevice, HackerContext>*) override;
	void run(CommandListState<HackerDeviceDirectMode, HackerContextDirectMode>*) override;
	bool noop(bool post, bool ignore_cto_pre, bool ignore_cto_post) override;

	template <class HackerDevice, class HackerContext>
	void RunFrameAnalysisDumpCommand(CommandListState<HackerDevice, HackerContext>* state);
};

class UpscalingFlipBBCommand : public CommandListCommand {
public:
	wstring ini_section;

	UpscalingFlipBBCommand(wstring section);
	~UpscalingFlipBBCommand();

	void run(CommandListState<HackerDevice, HackerContext>*) override;
	void run(CommandListState<HackerDeviceDirectMode, HackerContextDirectMode>*) override;

	template <class HackerDevice, class HackerContext>
	void RunUpscalingFlipBBCommand(CommandListState<HackerDevice, HackerContext>* state);
};

class Draw3DMigotoOverlayCommand : public CommandListCommand {
public:
	wstring ini_section;

	Draw3DMigotoOverlayCommand(const wchar_t *section) :
		ini_section(section)
	{}
	template <class HackerDevice, class HackerContext>
	void RunDraw3DMigotoOverlayCommand(CommandListState<HackerDevice, HackerContext>* state);

	void run(CommandListState<HackerDevice, HackerContext>*) override;
	void run(CommandListState<HackerDeviceDirectMode, HackerContextDirectMode>*) override;
};
class OverlayNoticeCommand : public CommandListCommand {
public:
	std::wstring notice;
	OverlayNoticeCommand() :
		notice(L"")
	{}
	void run(CommandListState<HackerDevice, HackerContext>*) override;
	void run(CommandListState<HackerDeviceDirectMode, HackerContextDirectMode>*) override;
};

void RunCommandList(HackerDevice *mHackerDevice,
		HackerContext *mHackerContext,
		CommandList *command_list, DrawCallInfo *call_info,
		bool post);
void RunResourceCommandList(HackerDevice *mHackerDevice,
		HackerContext *mHackerContext,
		CommandList *command_list, ID3D11Resource **resource,
		bool post);
void RunViewCommandList(HackerDevice *mHackerDevice,
		HackerContext *mHackerContext,
		CommandList *command_list, ID3D11View *view,
		bool post);

void RunCommandList(HackerDeviceDirectMode* mHackerDevice,
	HackerContextDirectMode* mHackerContext,
	CommandList* command_list, DrawCallInfo* call_info,
	bool post);
void RunResourceCommandList(HackerDeviceDirectMode* mHackerDevice,
	HackerContextDirectMode* mHackerContext,
	CommandList* command_list, ID3D11Resource** resource,
	bool post);
void RunViewCommandList(HackerDeviceDirectMode* mHackerDevice,
	HackerContextDirectMode* mHackerContext,
	CommandList* command_list, ID3D11View* view,
	bool post);

bool ParseRunExplicitCommandList(const wchar_t *section,
		const wchar_t *key, wstring *val,
		CommandList *explicit_command_list,
		CommandList *pre_command_list,
		CommandList *post_command_list,
		const wstring *ini_namespace);

bool ParseCommandListGeneralCommands(const wchar_t *section,
		const wchar_t *key, wstring *val, wstring* raw_line,
		CommandList *explicit_command_list,
		CommandList *pre_command_list, CommandList *post_command_list,
		const wstring *ini_namespace);
bool ParseCommandListIniParamOverride(const wchar_t *section,
		const wchar_t *key, wstring *val, CommandList *command_list,
		const wstring *ini_namespace);
bool ParseCommandListVariableAssignment(const wchar_t *section,
		const wchar_t *key, wstring *val, const wstring *raw_line,
		CommandList *command_list, CommandList *pre_command_list, CommandList *post_command_list,
		const wstring *ini_namespace);
bool ParseCommandListDynamicKeyAssignment(const wchar_t* section,
	const wchar_t* key, wstring* val, const wstring* raw_line,
	CommandList* command_list, CommandList* pre_command_list, CommandList* post_command_list,
	const wstring* ini_namespace);
bool ParseCommandListPersistIniGlobal(const wchar_t* section,
	const wchar_t* key, wstring* val, const wstring* raw_line,
	CommandList* command_list, CommandList* pre_command_list, CommandList* post_command_list,
	const wstring* ini_namespace);
bool ParseStagedResourceAssignments(const wchar_t *section,
	const wchar_t *key, wstring *val, const wstring *raw_line,
	CommandList *command_list, CommandList *pre_command_list, CommandList *post_command_list,
	const wstring *ini_namespace);
bool ParseCommandListResourceCopyDirective(const wchar_t *section,
		const wchar_t *key, wstring *val, CommandList *command_list,
		const wstring *ini_namespace);
bool ParseCommandListFlowControl(const wchar_t *section, const wstring *line,
		CommandList *pre_command_list, CommandList *post_command_list,
		const wstring *ini_namespace);
std::shared_ptr<RunLinkedCommandList>
		LinkCommandLists(CommandList *dst, CommandList *link, const wstring *ini_line);
void optimise_command_lists(HackerDevice *device);
void optimise_command_lists(HackerDeviceDirectMode* device);
bool parse_command_list_var_name(const wstring &name, const wstring *ini_namespace, Variable **target);
bool parse_command_list_ini_global_name(const wstring& name, const wstring* ini_namespace, Variable** target);
bool parse_command_list_persistent_ini_global_name(const wstring& name, const wstring* ini_namespace, Variable **target);
bool valid_variable_name(const wstring &name);
