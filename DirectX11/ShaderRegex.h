#pragma once

#include "CommandList.h"
#include "Globals.h"

#include <map>
#include <pcre2.h>
#include <set>
#include <string>
#include <vector>

class HackerShader;
enum class ShaderRegexCache {
	NO_CACHE,
	NO_MATCH,
	MATCH,
	PATCH
};

bool apply_shader_regex_groups(std::string *asm_text, const wchar_t *shader_type, std::string *shader_model, HackerShader *pShader, std::wstring *tagline, wchar_t *shader_cache_path, Geo11GPShaderCaches* pShaderCache, bool *all_dm = nullptr);
bool apply_shader_regex_groups(std::string *asm_text, const wchar_t *shader_type, std::string *shader_model, UINT64 shaderHash, ShaderOverride** ppShaderOverride, std::wstring *tagline, wchar_t *shader_cache_path, Geo11GPShaderCaches* pShaderCache, bool *all_dm = nullptr);
bool apply_shader_regex_groups(std::string* asm_text, const wchar_t* shader_type, std::string* shader_model, UINT64 shaderHash, ShaderOverride** ppShaderOverride, std::wstring* tagline, wchar_t* shader_cache_path, bool* all_dm = nullptr);
ShaderRegexCache load_shader_regex_cache(HackerShader *pShader, const wchar_t *shader_type, vector<::byte> *bytecode, std::wstring *tagline, bool *pReLinkOverride, wchar_t *shader_cache_path, Geo11GPShaderCaches* pShaderCache);
ShaderRegexCache load_shader_regex_cache(UINT64 shaderHash, ShaderOverride** ppShaderOverride, const wchar_t *shader_type, vector<::byte> *bytecode, std::wstring *tagline, bool* pReLinkOverride, wchar_t *shader_cache_path, Geo11GPShaderCaches* pShaderCache);
void save_shader_regex_cache_bin(UINT64 hash, const wchar_t *shader_type, const void* bytecode, SIZE_T bytecode_size, wchar_t *shader_cache_path);
void save_shader_regex_cache_bin(UINT64 hash, const wchar_t* shader_type, const void* bytecode, SIZE_T bytecode_size, Geo11GPShaderCaches* pShaderCache);
bool unlink_shader_regex_command_lists_and_filter_index(HackerShader *pShader);

void unescape_string(std::string &string);
typedef std::set<std::string> ShaderRegexTemps;
typedef std::set<std::string> ShaderRegexModels;

struct pattern_capture_group
{
	bool named;
	std::string group;
	int from;
	pattern_capture_group(std::string group) : named(true), group(group) {};// , from(0), to(0) {};
	pattern_capture_group(bool named, std::string group, int from) : named(named), group(group), from(from) {};
	bool operator==(const pattern_capture_group& pattern) {
		return pattern.group == group;
	}
	bool operator < (const pattern_capture_group& pattern) const
	{
		return (from < pattern.from);
	}
};
struct replace_capture_group
{
	int pattern_position_index;
	int from;
	int to;
	int active_from;
	int active_to;
	int inactive_from;
	int inactive_to;
	int effective_to;
	replace_capture_group(int pattern_position_index, int from, int to, int active_from, int active_to, int inactive_from, int inactive_to) : pattern_position_index(pattern_position_index), from(from), to(to), active_from(active_from), active_to(active_to), inactive_from(inactive_from), inactive_to(inactive_to), effective_to((active_from != active_to || inactive_from != inactive_to) ? max(active_to, inactive_to) : to){};
	bool operator < (const replace_capture_group& replace) const
	{
		return (effective_to < replace.effective_to);
	}
};
class ch_database;
class ShaderRegexGroup;
class ShaderRegexPattern {
public:
	pcre2_code *regex;

	ch_database* regex_ch;
	std::atomic<bool> chimera;
	std::string str_pattern;
	std::string replace_ch;

	std::string replace;

	bool do_replace;

	// These will be used later when we implement our own advanced
	// substitution to allow matches to be used between multiple patterns
	// in the one regex group, and to apply some (very) simple arithmetic
	// to convert byte offsets to constant buffer indexes and vice versa
	std::set<std::string> named_capture_groups;
	std::vector<pattern_capture_group> pattern_capture_groups_ch;
	std::vector<replace_capture_group> replace_capture_groups_ch;

	ShaderRegexPattern();
	~ShaderRegexPattern();

	bool compile(std::string *pattern);
	void chimera_scan_patterns();
	bool named_group_overlaps(ShaderRegexTemps &other_set);
	bool matches(std::string *asm_text, UINT64 hash, const wchar_t* type, std::wstring ini_section);
	bool patch(std::string *asm_text, ShaderRegexTemps *temp_regs, unsigned dcl_temps, UINT64 hash, const wchar_t* type, std::wstring ini_section);
};

// These are sorted to make sure we get consistent results between runs
// in case the user does something that winds up depending on the order:
typedef std::map<std::wstring, ShaderRegexPattern> ShaderRegexPatterns;
typedef std::vector<std::string> ShaderRegexDeclarations;

class ShaderRegexGroup {
public:
	bool direct_mode;
	std::wstring ini_section;

	ShaderRegexPatterns patterns;

	ShaderRegexDeclarations declarations;
	ShaderRegexModels shader_models;
	ShaderRegexTemps temp_regs;
	float filter_index;

	CommandList command_list;
	CommandList post_command_list;
	std::shared_ptr<RunLinkedCommandList> link;
	std::shared_ptr<RunLinkedCommandList> post_link;

	void apply_regex_patterns(std::string *asm_text, bool *match, bool *patch, UINT64 hash, const wchar_t* type);
	void link_command_lists_and_filter_index(HackerShader *pShader);
	void link_command_lists_and_filter_index(UINT64 shaderHash, ShaderOverride** ppShaderOverride);

	ShaderRegexGroup() :
		filter_index(FLT_MAX),
		direct_mode(false)
	{}
};

// Sorted to make sure that we always apply the regex patterns in a consistent
// order, in case the user writes multiple patterns that depend on each other:
typedef std::map<std::wstring, ShaderRegexGroup> ShaderRegexGroups;
extern ShaderRegexGroups shader_regex_groups;
extern std::vector<ShaderRegexGroup*> shader_regex_group_index;

// This hash is of all ShaderRegex sections and is used to determine if a
// cached shader is still valid and to avoid discarding regex patched shaders:
extern uint32_t shader_regex_hash;
