#pragma once

#include "CommandList.h"

#include <map>
#include <set>
#include <string>
#include <vector>

#include <pcre2.h>
#include "Globals.h"
class HackerShader;
enum class ShaderRegexCache {
	NO_CACHE,
	NO_MATCH,
	MATCH,
	PATCH
};

bool apply_shader_regex_groups(std::string *asm_text, const wchar_t *shader_type, std::string *shader_model, HackerShader *pShader, std::wstring *tagline, wchar_t *shader_cache_path, bool *all_dm = nullptr);
bool apply_shader_regex_groups(std::string *asm_text, const wchar_t *shader_type, std::string *shader_model, UINT64 shaderHash, ShaderOverride** ppShaderOverride, std::wstring *tagline, wchar_t *shader_cache_path, bool *all_dm = nullptr);
ShaderRegexCache load_shader_regex_cache(HackerShader *pShader, const wchar_t *shader_type, vector<byte> *bytecode, std::wstring *tagline, wchar_t *shader_cache_path);
ShaderRegexCache load_shader_regex_cache(UINT64 shaderHash, ShaderOverride** ppShaderOverride, const wchar_t *shader_type, vector<byte> *bytecode, std::wstring *tagline, wchar_t *shader_cache_path);
void save_shader_regex_cache_bin(UINT64 hash, const wchar_t *shader_type, const void* bytecode, SIZE_T bytecode_size, wchar_t *shader_cache_path);
bool unlink_shader_regex_command_lists_and_filter_index(HackerShader *pShader);

typedef std::set<std::string> ShaderRegexTemps;
typedef std::set<std::string> ShaderRegexModels;

class ShaderRegexPattern {
public:
	pcre2_code *regex;
	std::string replace;

	bool do_replace;

	// These will be used later when we implement our own advanced
	// substitution to allow matches to be used between multiple patterns
	// in the one regex group, and to apply some (very) simple arithmetic
	// to convert byte offsets to constant buffer indexes and vice versa
	std::set<std::string> named_capture_groups;

	ShaderRegexPattern();
	~ShaderRegexPattern();

	bool compile(std::string *pattern);
	bool named_group_overlaps(ShaderRegexTemps &other_set);
	bool matches(std::string *asm_text);
	bool patch(std::string *asm_text, ShaderRegexTemps *temp_regs, unsigned dcl_temps);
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

	void apply_regex_patterns(std::string *asm_text, bool *match, bool *patch);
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
