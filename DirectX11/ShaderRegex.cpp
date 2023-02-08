#include "ShaderRegex.h"

#include "CommandList.h"
#include "globals.h" // For ShaderOverride FIXME: This should be in a separate header
#include "HackerShader.h"
#include "Hunting.h"
#include "IniHandler.h"
#include "log.h"
#include "ThreadPool.h"

#include <algorithm>
#include <ch.h>
#include <filesystem>
#include <iterator>

ShaderRegexGroups shader_regex_groups;
std::vector<ShaderRegexGroup*> shader_regex_group_index;
uint32_t shader_regex_hash;
static ch_database* regex_ch_pattern_named_capture = NULL;
static ch_database* regex_ch_replace_named_capture = NULL;
static bool chimera_named_capture_error = false;
static void log_pcre2_error_nonl(int err, char *fmt, ...)
{
	PCRE2_UCHAR buf[120]; // doco says "120 code units is ample"
	va_list ap;

	pcre2_get_error_message(err, buf, sizeof(buf));

	va_start(ap, fmt);
	vLogInfo(fmt, ap);
	va_end(ap);

	LogInfo(": %s\n", buf);
}

static bool get_shader_model(std::string *asm_text, std::string *shader_model)
{
	size_t shader_model_pos;

	for (
		shader_model_pos = asm_text->find("\n");
		shader_model_pos != std::string::npos && (*asm_text)[shader_model_pos + 1] == '/';
		shader_model_pos = asm_text->find("\n", shader_model_pos + 1)
	) {}

	if (shader_model_pos == std::string::npos)
		return false;

	*shader_model = asm_text->substr(shader_model_pos + 1, asm_text->find("\n", shader_model_pos + 1) - shader_model_pos - 1);
	return true;
}

static bool find_dcl_end(std::string *asm_text, size_t *dcl_end_pos)
{
	// FIXME: Might be better to scan forwards

	*dcl_end_pos = asm_text->rfind("\ndcl_");
	*dcl_end_pos = asm_text->find("\n", *dcl_end_pos + 1);

	if (*dcl_end_pos == std::string::npos) {
		LogInfo("WARNING: Unable to locate end of shader declarations!\n");
		return false;
	}

	return true;
}

static bool insert_declarations(std::string *asm_text, ShaderRegexDeclarations *declarations)
{
	ShaderRegexDeclarations::iterator i;
	std::string insert_str;
	size_t dcl_end;
	bool patch = false;

	if (!find_dcl_end(asm_text, &dcl_end))
		return false;

	for (i = declarations->begin(); i != declarations->end(); i++) {
		insert_str = std::string("\n") + *i;

		if (asm_text->find(insert_str + std::string("\n")) != std::string::npos)
			continue;

		asm_text->insert(dcl_end, insert_str);
		dcl_end += insert_str.size();

		patch = true;
	}

	return patch;
}

static bool find_dcl_temps(std::string *asm_text, size_t *dcl_temps_pos)
{
	// Could use regex for this as well, but given we only need to find a
	// constant string it will be more efficient to just do this:
	*dcl_temps_pos = asm_text->find("\ndcl_temps ", 0);

	if (*dcl_temps_pos == std::string::npos)
		return false;

	return true;
}

static unsigned get_dcl_temps(std::string *asm_text)
{
	size_t dcl_temps;
	unsigned tmp_regs = 0;

	if (!find_dcl_temps(asm_text, &dcl_temps))
		return 0;

	tmp_regs = stoul(asm_text->substr(dcl_temps + 10, 4));
	LogInfo("Found dcl_temps %d\n", tmp_regs);

	return tmp_regs;
}

static bool update_dcl_temps(std::string *asm_text, size_t new_val)
{
	size_t dcl_temps, dcl_temps_end, dcl_end;
	std::string insert_str;

	if (find_dcl_temps(asm_text, &dcl_temps)) {
		dcl_temps += 11;
		dcl_temps_end = asm_text->find("\n", dcl_temps);
		LogInfo("Updating dcl_temps %Iu\n", new_val);
		asm_text->replace(dcl_temps, dcl_temps_end - dcl_temps, std::to_string(new_val));
		return true;
	}

	if (!find_dcl_end(asm_text, &dcl_end))
		return false;

	insert_str = std::string("\ndcl_temps ") + std::to_string(new_val);
	LogInfo("Inserting dcl_temps %Iu\n", new_val);
	asm_text->insert(dcl_end, insert_str);
	dcl_end += insert_str.size();

	return true;
}

ShaderRegexPattern::ShaderRegexPattern() :
	regex(NULL),
	regex_ch(NULL),
	do_replace(false), 
	chimera(G->shader_regex_patch_mode > 3)
{
}

ShaderRegexPattern::~ShaderRegexPattern()
{
	pcre2_code_free(regex);
	ch_free_database(regex_ch);
}
struct ch_match_replace_named_groups
{
	ShaderRegexPattern* pattern;
	std::map<unsigned int, ch_error_event_t> errors;
};
struct ch_match_pattern_named_groups
{
	unsigned int numbered;
	ShaderRegexPattern* pattern;
	std::map<unsigned int, ch_error_event_t> errors;
};
ch_callback_t HS_CDECL ch_replace_named_groups_match_event_handler(unsigned int id,
	unsigned long long from,
	unsigned long long to,
	unsigned int flags,
	unsigned int size,
	const ch_capture_t* captured,
	void* ctx)
{
	std::string group;
	int x = from + 1;
	while (x < from + 3)
	{
		if (isalnum(*(((ch_match_replace_named_groups*)ctx)->pattern->replace_ch.begin() + x)) || *(((ch_match_replace_named_groups*)ctx)->pattern->replace_ch.begin() + x) == '_')
		{
			group += (*(((ch_match_replace_named_groups*)ctx)->pattern->replace_ch.begin() + x));
			while (x + 1 < ((ch_match_replace_named_groups*)ctx)->pattern->replace_ch.size())
			{
				x++;
				if (!isalnum(*(((ch_match_replace_named_groups*)ctx)->pattern->replace_ch.begin() + x)) && *(((ch_match_replace_named_groups*)ctx)->pattern->replace_ch.begin() + x) != '_')
					break;
				group += (*(((ch_match_replace_named_groups*)ctx)->pattern->replace_ch.begin() + x));
			}
		}
		if (group.size() > 0)
			break;
		x++;
	}
	bool active = false;
	bool conditional = false;
	int active_from = 0;
	int active_to = 0;
	int inactive_from = 0;
	int inactive_to = 0;
	if ((*(((ch_match_replace_named_groups*)ctx)->pattern->replace_ch.begin() + from + 1)) == '{')
	{
		if (*(((ch_match_replace_named_groups*)ctx)->pattern->replace_ch.begin() + x) != '}')
		{
			if (*(((ch_match_replace_named_groups*)ctx)->pattern->replace_ch.begin() + x) == ':')
			{
				x++;
				if (*(((ch_match_replace_named_groups*)ctx)->pattern->replace_ch.begin() + x) == '+')
				{
					conditional = true;
					active = true;
					x++;
					active_from = x;
				}
				else if (*(((ch_match_replace_named_groups*)ctx)->pattern->replace_ch.begin() + x) == '-')
				{
					conditional = true;
					active = false;
					x++;
					inactive_from = x;
				}
			}
			int parenthesis_count = 1;
			while (x + 1 < ((ch_match_replace_named_groups*)ctx)->pattern->replace_ch.size())
			{
				x++;
				if (*(((ch_match_replace_named_groups*)ctx)->pattern->replace_ch.begin() + x) == '{')
					parenthesis_count++;
				else if (*(((ch_match_replace_named_groups*)ctx)->pattern->replace_ch.begin() + x) == '}')
				{
					parenthesis_count--;
					if (parenthesis_count == 0) {
						if (conditional)
						{
							if (active)
								active_to = x;
							else 
								inactive_to = x;
						}
						break;
					}
				}
				else if (parenthesis_count == 1 && *(((ch_match_replace_named_groups*)ctx)->pattern->replace_ch.begin() + x) == ':')
				{
					if (active)
					{
						active_to = x;
						x++;
						if (*(((ch_match_replace_named_groups*)ctx)->pattern->replace_ch.begin() + x) == '}')
						{
							inactive_from = x;
							inactive_to = x;
						}else
							inactive_from = x;
						active = false;
					}
					else {
						inactive_to = x;
						x++;
						if (*(((ch_match_replace_named_groups*)ctx)->pattern->replace_ch.begin() + x) == '}')
						{
							active_from = x;
							active_to = x;
						}
						else
							active_from = x;
						active = true;
					}
				}
			}
		}
	}
	if (group.size() > 0)
	{
		auto it = std::find(((ch_match_replace_named_groups*)ctx)->pattern->pattern_capture_groups_ch.begin(), ((ch_match_replace_named_groups*)ctx)->pattern->pattern_capture_groups_ch.end(), pattern_capture_group(group));
		if (it != ((ch_match_replace_named_groups*)ctx)->pattern->pattern_capture_groups_ch.end())
			((ch_match_replace_named_groups*)ctx)->pattern->replace_capture_groups_ch.emplace_back(replace_capture_group(it - ((ch_match_replace_named_groups*)ctx)->pattern->pattern_capture_groups_ch.begin(), from, to, active_from, active_to, inactive_from, inactive_to));
	}
	return CH_CALLBACK_CONTINUE;
}
ch_callback_t HS_CDECL ch_replace_named_groups_match_error_event_handler(
	ch_error_event_t error_type,
	unsigned int id, void* info,
	void* ctx)
{
	((ch_match_replace_named_groups*)ctx)->errors[id] = error_type;
	return CH_CALLBACK_TERMINATE;
}
ch_callback_t HS_CDECL ch_pattern_named_groups_match_event_handler(unsigned int id,
	unsigned long long from,
	unsigned long long to,
	unsigned int flags,
	unsigned int size,
	const ch_capture_t* captured,
	void* ctx)
{
	bool name = false;
	std::string group;
	int x = from + 1;
	while (x < from + 4)
	{
		if ((*(((ch_match_pattern_named_groups*)ctx)->pattern->str_pattern.begin() + x) == '<') || (*(((ch_match_pattern_named_groups*)ctx)->pattern->str_pattern.begin() + x) == '\'')) {
			name = true;
			while (x + 1 < ((ch_match_pattern_named_groups*)ctx)->pattern->str_pattern.size())
			{
				x++;
				if ((*(((ch_match_pattern_named_groups*)ctx)->pattern->str_pattern.begin() + x) == '>') || (*(((ch_match_pattern_named_groups*)ctx)->pattern->str_pattern.begin() + x) == '\''))
					break;
				group += (*(((ch_match_pattern_named_groups*)ctx)->pattern->str_pattern.begin() + x));
			}
		}
		if (name)
			break;
		x++;
	}
	if (name)
		((ch_match_pattern_named_groups*)ctx)->pattern->pattern_capture_groups_ch.emplace_back(pattern_capture_group(true, group, from));// , _to, optional));
	else
	{
		((ch_match_pattern_named_groups*)ctx)->pattern->pattern_capture_groups_ch.emplace_back(pattern_capture_group(false, std::to_string(((ch_match_pattern_named_groups*)ctx)->numbered), from));// , _to, optional));
		((ch_match_pattern_named_groups*)ctx)->numbered++;
	}
	return CH_CALLBACK_CONTINUE;
}
ch_callback_t HS_CDECL ch_pattern_named_groups_match_error_event_handler(
	ch_error_event_t error_type,
	unsigned int id, void* info,
	void* ctx)
{
	((ch_match_pattern_named_groups*)ctx)->errors[id] = error_type;
	return CH_CALLBACK_TERMINATE;
}
static ch_scratch_t* scratch_ch = NULL;
static bool transferred_scratch = false;
bool ShaderRegexPattern::compile(std::string *pattern)
{
	uint32_t name_table_entry_size;
	uint32_t name_table_count;
	uint32_t i;
	PCRE2_SPTR name_table;
	PCRE2_SIZE err_off;
	int err;

	Globals* globals = G;
	str_pattern = *pattern;
	switch (G->shader_regex_patch_mode)
	{
	case 4:
	case 5:
		G->shader_regex_compile_async++;
		boost::asio::post(*(get_regex_compile_pool()), [this, globals]()
			{
				ch_compile_error* err_ch = nullptr;
				ch_compile(str_pattern.c_str(), CH_FLAG_CASELESS | CH_FLAG_MULTILINE | CH_FLAG_SINGLEMATCH, CH_MODE_GROUPS, NULL, &regex_ch, &err_ch);
				EnterCriticalSectionPretty(&globals->shader_regex_compile_cs);
				if (!regex_ch)
				{
					LogInfo("  WARNING: chimera regex compilation failed : %s\n", err_ch->message);
					chimera = false;
					goto end;
				}
				ch_error_t error = ch_alloc_scratch(regex_ch, &scratch_ch);
				if (error != CH_SUCCESS) {
					LogInfo("  WARNING: chimera alloc stratch error : %i\n", error);
					chimera = false;
				}
			end:
				int count = --globals->shader_regex_compile_async;
				if (count == 0) {
					LogInfo("chimera patterns compiled \n");
					boost::asio::post([]()
					{
						delete_regex_compile_pool();
						LogInfo("chimera regex compile thread pool deleted \n");
					});
				}
				LeaveCriticalSection(&globals->shader_regex_compile_cs);
			});
	default:
	// CASELESS is for compatibility with d3dcompiler_46 & 47 without
	// having to always remember to account for the dcl_constantbuffer
	// differences:
		regex = pcre2_compile((PCRE2_SPTR)pattern->c_str(),
			pattern->length(), // or PCRE2_ZERO_TERMINATED
			PCRE2_CASELESS | PCRE2_MULTILINE,
			&err, &err_off, NULL);
		if (!regex) {
			log_pcre2_error_nonl(err, "  WARNING: PCRE2 regex compilation failed at offset %u", (unsigned)err_off);
			return false;
		}

		// TODO: Use callback to confirm that JIT does actually get used, as in
		// some cases pcre2 can fall back to using the slower interpreter
		pcre2_jit_compile(regex, 0);

		pcre2_pattern_info(regex, PCRE2_INFO_NAMECOUNT, &name_table_count);
		pcre2_pattern_info(regex, PCRE2_INFO_NAMEENTRYSIZE, &name_table_entry_size);
		pcre2_pattern_info(regex, PCRE2_INFO_NAMETABLE, &name_table);

		static_assert(PCRE2_CODE_UNIT_WIDTH == 8, "Need to fix name table parsing for non-8bit pcre2");
		for (i = 0; i < name_table_count; i++)
			named_capture_groups.insert(std::string((char*)(name_table + name_table_entry_size * i + 2)));
	}

	return true;
}

void ShaderRegexPattern::chimera_scan_patterns()
{
	if (G->shader_regex_patch_mode > 3)
	{ 
		if (chimera_named_capture_error) {
			chimera = false;
			return;
		}
		ch_compile_error_t* err_ch;
		ch_error_t error;
		ch_match_replace_named_groups ch_replace_data;
		ch_match_pattern_named_groups ch_pattern_data;
		if (!regex_ch_pattern_named_capture)
		{
			ch_compile("(?:(?<=^)|(?<=[^\\\\]))\\((\\?\\'|\\?\\<|\\?P\\<|[^\\?])", CH_FLAG_CASELESS | CH_FLAG_MULTILINE, CH_MODE_NOGROUPS, NULL, &regex_ch_pattern_named_capture, &err_ch);
			if (!regex_ch_pattern_named_capture)
			{
				chimera_named_capture_error = true;
				LogInfo("  WARNING: chimera pattern named capture regex compilation failed : %s\n", err_ch->message);
			}
			else
			{
				error = ch_alloc_scratch(regex_ch_pattern_named_capture, &scratch_ch);
				if (error != CH_SUCCESS)
				{
					chimera_named_capture_error = true;
					LogInfo("  WARNING: chimera alloc stratch error : %i\n", error);
				}
			}
		}
		if (chimera_named_capture_error) {
			chimera = false;
			return;
		}
		ch_pattern_data.numbered = 1;
		ch_pattern_data.pattern = this;
		ch_error_t err = ch_scan(regex_ch_pattern_named_capture, str_pattern.c_str(), str_pattern.length(), 0, scratch_ch, ch_pattern_named_groups_match_event_handler, ch_pattern_named_groups_match_error_event_handler, &ch_pattern_data);
		if (err != CH_SUCCESS) {
			chimera = false;
			LogInfo("  WARNING: chimera pattern named capture match error : %i\n", err);
			return;
		}
		if (ch_pattern_data.errors.size() > 0)
		{
			for (UINT x = 0; x < ch_pattern_data.errors.size(); x++) {
				chimera = false;
				LogInfo("  WARNING: chimera pattern named capture match error : %i\n", ch_pattern_data.errors[x]);
			}
			return;
		}
		std::sort(pattern_capture_groups_ch.begin(), pattern_capture_groups_ch.end());
		pattern_capture_groups_ch.insert(pattern_capture_groups_ch.begin(), pattern_capture_group(false, "0", 0));
					
		replace_ch = replace;
		unescape_string(replace_ch);
		ch_replace_data.pattern = this;
		if (!regex_ch_replace_named_capture)
		{
			ch_compile("\\$([A-Za-z0-9_]{1,}|\\{[A-Za-z0-9_]{1,}(\\}|\\:\\+|\\:\\-))", CH_FLAG_CASELESS | CH_FLAG_MULTILINE, CH_MODE_NOGROUPS, NULL, &regex_ch_replace_named_capture, &err_ch);
			if (!regex_ch_pattern_named_capture) {
				chimera_named_capture_error = true;
				LogInfo("  WARNING: chimera replace named capture regex compilation failed : %s\n", err_ch->message);
			}
			else {
				ch_error_t err = ch_alloc_scratch(regex_ch_replace_named_capture, &scratch_ch);
				if (err != CH_SUCCESS) {
					chimera_named_capture_error = true;
					LogInfo("  WARNING: chimera alloc stratch error : %i\n", err);
				}
			}
		}
		if (chimera_named_capture_error)
		{
			chimera = false;
			return;
		}
		err = ch_scan(regex_ch_replace_named_capture, replace_ch.c_str(), replace_ch.length(), 0, scratch_ch, ch_replace_named_groups_match_event_handler, ch_replace_named_groups_match_error_event_handler, &ch_replace_data);
		if (err != CH_SUCCESS) {
			chimera = false;
			LogInfo("  WARNING: chimera pattern named capture match error : %i\n", err);
			return;
		}
		if (ch_replace_data.errors.size() > 0)
		{
			for (UINT x = 0; x < ch_replace_data.errors.size(); x++) {
				chimera = false;
				LogInfo("  WARNING: chimera pattern named capture match error : %i\n", ch_replace_data.errors[x]);
			}
			return;
		}
		std::sort(replace_capture_groups_ch.begin(), replace_capture_groups_ch.end());
	}
}

bool ShaderRegexPattern::named_group_overlaps(ShaderRegexTemps &other_set)
{
	ShaderRegexTemps intersection;

	// C++ why you be so verbose?
	std::set_intersection(
				named_capture_groups.begin(),
				named_capture_groups.end(),
				other_set.begin(),
				other_set.end(),
				std::inserter(intersection, intersection.begin()));

	return intersection.size() != 0;
}
struct ch_match
{
	bool match;
	std::map<unsigned int, ch_error_event_t> errors;
};
ch_callback_t HS_CDECL _ch_match_event_handler(unsigned int id,
	unsigned long long from,
	unsigned long long to,
	unsigned int flags,
	unsigned int size,
	const ch_capture_t* captured,
	void* ctx)
{
	((ch_match*)ctx)->match = true;
	return CH_CALLBACK_CONTINUE;
}
struct ch_patch
{
	bool patch;
	std::string* asm_text;
	std::string replace_template;
	std::map<unsigned int, std::pair<unsigned int, std::string>> replace;
	ShaderRegexPattern* pattern;
	std::map<unsigned int, ch_error_event_t> errors;
};
static bool process_capture_group(replace_capture_group* replace_group, std::string* replace_str, const ch_capture_t* captured, void* ctx, unsigned int size, int &x)
{
	if (replace_group->active_from != replace_group->active_to || replace_group->inactive_from != replace_group->inactive_to)
	{
		LogDebug("process_capture_group x - %i \n", x);
		if (replace_group->active_from < replace_group->inactive_from)
		{
			if (*(replace_str->begin() + replace_group->inactive_to) == '}')
				replace_str->erase(replace_group->inactive_to, 1);
			if (replace_group->pattern_position_index < size && captured[replace_group->pattern_position_index].flags == CH_CAPTURE_FLAG_ACTIVE)
			{
				if (replace_group->inactive_from == replace_group->inactive_to)
					replace_str->erase(replace_group->inactive_from - 1, 1);
				else
				{
					if (x > 0)
					{
						replace_capture_group* _replace_group = &(((ch_patch*)ctx)->pattern->replace_capture_groups_ch)[x - 1];
						while (replace_group->inactive_from <= _replace_group->from)
						{
							x--;
							LogDebug("process_capture_group x - %i \n", x);
							if (x == 0)
								break;
							_replace_group = &(((ch_patch*)ctx)->pattern->replace_capture_groups_ch)[x - 1];
						}
					}
					replace_str->erase(replace_group->inactive_from, replace_group->inactive_to - replace_group->inactive_from);
					if (*(replace_str->begin() + replace_group->inactive_from - 1) == ':')
						replace_str->erase(replace_group->inactive_from - 1, 1);
				}
				if (x > 0)
				{
					replace_capture_group* _replace_group = &(((ch_patch*)ctx)->pattern->replace_capture_groups_ch)[x - 1];
					while (replace_group->active_from <= _replace_group->from)
					{
						x--;
						LogDebug("process_capture_group x - %i \n", x);
						if (!process_capture_group(_replace_group, replace_str, captured, ctx, size, x))
							return false;
						if (x == 0)
							break;
						_replace_group = &(((ch_patch*)ctx)->pattern->replace_capture_groups_ch)[x - 1];
					}
				}
			}
			else
			{
				if (replace_group->inactive_from == replace_group->inactive_to)
					replace_str->erase(replace_group->inactive_from - 1, 1);
				else
				{
					if (x > 0)
					{
						replace_capture_group* _replace_group = &(((ch_patch*)ctx)->pattern->replace_capture_groups_ch)[x - 1];
						while (replace_group->inactive_from <= _replace_group->from)
						{
							x--;
							LogDebug("process_capture_group x - %i \n", x);
							if (!process_capture_group(_replace_group, replace_str, captured, ctx, size, x))
								return false;
							if (x == 0)
								break;
							_replace_group = &(((ch_patch*)ctx)->pattern->replace_capture_groups_ch)[x - 1];
						}
					}
					if (*(replace_str->begin() + replace_group->inactive_from - 1) == ':')
						replace_str->erase(replace_group->inactive_from - 1, 1);
				}
				if (replace_group->active_to != replace_group->active_from)
				{
					if (x > 0)
					{
						replace_capture_group* _replace_group = &(((ch_patch*)ctx)->pattern->replace_capture_groups_ch)[x - 1];
						while (replace_group->active_from <= _replace_group->from)
						{
							x--;
							LogDebug("process_capture_group x - %i \n", x);
							if (x == 0)
								break;
							_replace_group = &(((ch_patch*)ctx)->pattern->replace_capture_groups_ch)[x - 1];
						}
					}
					replace_str->erase(replace_group->active_from, replace_group->active_to - replace_group->active_from);
				}
			}
		}
		else {
			if (*(replace_str->begin() + replace_group->active_to) == '}')
				replace_str->erase(replace_group->active_to, 1);
			if (replace_group->pattern_position_index >= size || captured[replace_group->pattern_position_index].flags == CH_CAPTURE_FLAG_INACTIVE)
			{
				if (replace_group->active_from == replace_group->active_to)
					replace_str->erase(replace_group->inactive_from - 1, 1);
				else
				{
					if (x > 0)
					{
						replace_capture_group* _replace_group = &(((ch_patch*)ctx)->pattern->replace_capture_groups_ch)[x - 1];
						while (replace_group->active_from <= _replace_group->from)
						{
							x--;
							LogDebug("process_capture_group x - %i \n", x);
							if (x == 0)
								break;
							_replace_group = &(((ch_patch*)ctx)->pattern->replace_capture_groups_ch)[x - 1];
						}
					}
					replace_str->erase(replace_group->active_from, replace_group->active_to - replace_group->active_from);
					if (*(replace_str->begin() + replace_group->active_from - 1) == ':')
						replace_str->erase(replace_group->active_from - 1, 1);
				}
				if (x > 0)
				{
					replace_capture_group* _replace_group = &(((ch_patch*)ctx)->pattern->replace_capture_groups_ch)[x - 1];
					while (replace_group->inactive_from <= _replace_group->from)
					{
						x--;
						LogDebug("process_capture_group x - %i \n", x);
						if (!process_capture_group(_replace_group, replace_str, captured, ctx, size, x))
							return false;
						if (x == 0)
							break;
						_replace_group = &(((ch_patch*)ctx)->pattern->replace_capture_groups_ch)[x - 1];
					}
				}
			}
			else
			{
				if (replace_group->active_from == replace_group->active_to)
					replace_str->erase(replace_group->inactive_from - 1, 1);
				else
				{
					if (x > 0)
					{
						replace_capture_group* _replace_group = &(((ch_patch*)ctx)->pattern->replace_capture_groups_ch)[x - 1];
						while (replace_group->active_from <= _replace_group->from)
						{
							x--;
							LogDebug("process_capture_group x - %i \n", x);
							if (!process_capture_group(_replace_group, replace_str, captured, ctx, size, x))
								return false;
							if (x == 0)
								break;
							_replace_group = &(((ch_patch*)ctx)->pattern->replace_capture_groups_ch)[x - 1];
						}
					}
					if (*(replace_str->begin() + replace_group->active_from - 1) == ':')
						replace_str->erase(replace_group->active_from - 1, 1);
				}
				if (replace_group->inactive_from != replace_group->inactive_to)
				{
					if (x > 0)
					{
						replace_capture_group* _replace_group = &(((ch_patch*)ctx)->pattern->replace_capture_groups_ch)[x - 1];
						while (replace_group->inactive_from <= _replace_group->from)
						{
							x--;
							LogDebug("process_capture_group x - %i \n", x);
							if (x == 0)
								break;
							_replace_group = &(((ch_patch*)ctx)->pattern->replace_capture_groups_ch)[x - 1];
						}
					}
					replace_str->erase(replace_group->inactive_from, replace_group->inactive_to - replace_group->inactive_from);
				}
			}
		}
		LogDebug("  replace size - %i, erase from - %i, erase to - %i, x - %i \n", replace_str->size(), replace_group->from, replace_group->to, x);
		replace_str->erase(replace_group->from, replace_group->to - replace_group->from);
	}
	else {
		if (replace_group->pattern_position_index >= size)
			return false;
		replace_str->replace(replace_group->from, replace_group->to - replace_group->from, std::string(((ch_patch*)ctx)->asm_text->begin() + captured[replace_group->pattern_position_index].from, ((ch_patch*)ctx)->asm_text->begin() + captured[replace_group->pattern_position_index].to));
	}
	return true;
}
ch_callback_t HS_CDECL ch_patch_event_handler(unsigned int id,
	unsigned long long from,
	unsigned long long to,
	unsigned int flags,
	unsigned int size,
	const ch_capture_t* captured,
	void* ctx)
{
	if (((ch_patch*)ctx)->pattern->pattern_capture_groups_ch.size() < size){
		LogDebug(" chimera shader regex- parsed captured size mistmatch \n");
		return CH_CALLBACK_TERMINATE;
	}
	((ch_patch*)ctx)->replace[from] = std::make_pair(to, ((ch_patch*)ctx)->replace_template);
	std::string* replace_str = &((ch_patch*)ctx)->replace[from].second;
	if (((ch_patch*)ctx)->pattern->replace_capture_groups_ch.size() > 0)
	{
		for (int x = ((int)((ch_patch*)ctx)->pattern->replace_capture_groups_ch.size()) - 1; x >= 0; x--)
		{
			replace_capture_group* replace_group = &(((ch_patch*)ctx)->pattern->replace_capture_groups_ch)[x];
			if (!process_capture_group(replace_group, replace_str, captured, ctx, size, x))
				return CH_CALLBACK_TERMINATE;
		}
	}
	((ch_patch*)ctx)->patch = true;
	return CH_CALLBACK_CONTINUE;
}
ch_callback_t HS_CDECL ch_match_error_event_handler(
	ch_error_event_t error_type,
	unsigned int id, void* info,
	void* ctx)
{
	((ch_match*)ctx)->errors[id] = error_type;
	return CH_CALLBACK_TERMINATE;
}
ch_callback_t HS_CDECL ch_patch_error_event_handler(
	ch_error_event_t error_type,
	unsigned int id, void* info,
	void* ctx)
{
	((ch_patch*)ctx)->errors[id] = error_type;
	return CH_CALLBACK_TERMINATE;
}
bool ShaderRegexPattern::matches(std::string *asm_text, UINT64 hash, const wchar_t* type, std::wstring ini_section)
{
	ch_error_t rc_ch;
	ch_match match_data_ch;
	if (chimera && G->shader_regex_compile_async == 0)
	{
		LogInfo("chimera \n");
		match_data_ch.match = false;
		if (!get_tls()->scratch_ch) {
			if (!transferred_scratch) {
				get_tls()->scratch_ch = scratch_ch;
				transferred_scratch = true;
			}
			else
			{
				rc_ch = ch_clone_scratch(scratch_ch, &get_tls()->scratch_ch);
				if (rc_ch != CH_SUCCESS) {
					LogInfo("  WARNING: chimera clone stratch error : %i\n", rc_ch);
					chimera = false;
					goto pcre2;
				}
			}
		}
		rc_ch = ch_scan(regex_ch, asm_text->c_str(), asm_text->length(), 0, get_tls()->scratch_ch, _ch_match_event_handler, ch_match_error_event_handler, &match_data_ch);
		
		if (match_data_ch.errors.size() > 0)
		{
			for (UINT x = 0; x < match_data_ch.errors.size(); x++)
				LogInfo("  WARNING: chimera regex match pattern error : %i\n", match_data_ch.errors[x]);
			chimera = false;
			goto pcre2;
		}
		if (rc_ch == CH_SCAN_TERMINATED)
		{
			LogInfo("  WARNING: chimera regex match terminated \n");
			chimera = false;
			goto pcre2;
		}
		else if (rc_ch != CH_SUCCESS) {
			LogInfo("  WARNING: chimera regex match error : %i\n", rc_ch);
			chimera = false;
			goto pcre2;
		}
		return match_data_ch.match;
	}
pcre2:
	LogInfo("pcre2 \n");
	pcre2_match_data* match_data = NULL;
	bool match = false;
	int rc;

	// TODO: Assign per-thread JIT stack if the default 32K turns out to be
	// insufficient. Can probably store this in the context, as that is
	// supposed to be per-thread, or use thread local storage.

	match_data = pcre2_match_data_create_from_pattern(regex, NULL);

	// TODO: Consider using pcre2_jit_match - doco claims 10% faster, but
	// has less sanity checks. TODO: Use callback to confirm JIT was used
	rc = pcre2_match(regex, (PCRE2_SPTR)asm_text->c_str(), asm_text->length(), 0, 0, match_data, NULL);
	if (rc == PCRE2_ERROR_NOMATCH)
		goto out_free;
	if (rc < 0) {
		log_pcre2_error_nonl(rc, "  WARNING: regex match error");
		goto out_free;
	}

	match = true;

out_free:
	pcre2_match_data_free(match_data);
	return match;
}

static void replacement_search_and_replace(std::string &str, std::string *search, std::string *replace)
{
	size_t pos;

	for (pos = str.find(*search); pos != std::string::npos; pos = str.find(*search, pos + 1)) {
		if (pos > 0 && (str[pos-1] == '$' || str[pos-1] == '\\'))
			continue;

		str.replace(pos, search->length(), *replace);
	}
}

static void substitute_temp_regs(std::string &replacement, ShaderRegexTemps *temp_regs, unsigned dcl_temps)
{
	ShaderRegexTemps::iterator i;
	unsigned tmp_reg = dcl_temps;
	std::string search_str, repl_str;

	for (i = temp_regs->begin(); i != temp_regs->end(); i++, tmp_reg++) {
		repl_str = std::string("r") + std::to_string(tmp_reg);

		search_str = std::string("$") + *i;
		replacement_search_and_replace(replacement, &search_str, &repl_str);

		search_str = std::string("${") + *i + std::string("}");
		replacement_search_and_replace(replacement, &search_str, &repl_str);
	}
}

bool ShaderRegexPattern::patch(std::string *asm_text, ShaderRegexTemps *temp_regs, unsigned dcl_temps, UINT64 hash, const wchar_t *type, std::wstring ini_section)
{
	pcre2_match_data *match_data = NULL;
	PCRE2_SIZE est_size, output_size;
	std::string replace_copy;
	PCRE2_UCHAR *buf = NULL;
	bool patch = false;
	uint32_t options;
	int rc;

	ch_error_t rc_ch;
	ch_patch patch_data_ch;
	// We operate on a copy of the replace string so that future shaders
	// don't get our temporary register numbers:
	if (chimera && G->shader_regex_compile_async == 0)
	{
		LogInfo("chimera \n");
		replace_copy = replace_ch;
		patch_data_ch.patch = false;
		patch_data_ch.asm_text = asm_text;
		patch_data_ch.replace_template = replace_copy;
		patch_data_ch.pattern = this;
		if (!get_tls()->scratch_ch) {
			if (!transferred_scratch) {
				get_tls()->scratch_ch = scratch_ch;
				transferred_scratch = true;
			}
			else
			{
				rc_ch = ch_clone_scratch(scratch_ch, &get_tls()->scratch_ch);
				if (rc_ch != CH_SUCCESS) {
					LogInfo("  WARNING: chimera clone stratch error : %i\n", rc_ch);
					chimera = false;
					goto pcre2;
				}
			}
		}
		rc_ch = ch_scan(regex_ch, asm_text->c_str(), asm_text->length(), 0, get_tls()->scratch_ch, ch_patch_event_handler, ch_patch_error_event_handler, &patch_data_ch);
		
		if (patch_data_ch.errors.size() > 0) {
			for (UINT x = 0; x < patch_data_ch.errors.size(); x++)
				LogInfo("  WARNING: chimera regex patch pattern error : %i\n", patch_data_ch.errors[x]);
			chimera = false;
			goto pcre2;
		}
		if (rc_ch == CH_SCAN_TERMINATED)
		{
			//wchar_t fileName[MAX_PATH];
			//std::experimental::filesystem::path p(ini_section);
			//swprintf_s(fileName, MAX_PATH, L"%016llx-%ls-%s_CH_SCAN_TERMINATED.txt", hash, type, p.filename().c_str());
			//wchar_t fullName[MAX_PATH];
			//swprintf_s(fullName, MAX_PATH, L"%ls\\%ls", G->DM_AUTO_PATCH_FAILURE_PATH, fileName);
			//LogDebug("%ls \n", fullName);
			//string hlslText, errText;
			//WriteASM(asm_text, &hlslText, &errText, fullName);
			LogInfo("  WARNING: chimera regex patch terminated \n");
			chimera = false;
			goto pcre2;
		}else if (rc_ch != CH_SUCCESS) {
			LogInfo("  WARNING: chimera regex patch error : %i\n", rc_ch);
			chimera = false;
			goto pcre2;
		}
		if (patch_data_ch.patch)
		{
			for (std::map<unsigned int, std::pair<unsigned int, std::string>>::reverse_iterator i = patch_data_ch.replace.rbegin();
				i != patch_data_ch.replace.rend(); ++i) {
				substitute_temp_regs(i->second.second, temp_regs, dcl_temps);
				asm_text->replace(i->first, i->second.first - i->first, i->second.second);
			}
		}
		return patch_data_ch.patch;
	}
pcre2:
	LogInfo("pcre2 \n");	
	replace_copy = replace;
	substitute_temp_regs(replace_copy, temp_regs, dcl_temps);
	static_assert(PCRE2_CODE_UNIT_WIDTH == 8, "Need to fix output buffer allocation for non-8bit pcre2");
	// TODO: Allow named capture groups from other patterns in the same
	// regex group to be substituted in, and provide some simple arithmetic
	// operators to e.g. allow a constant buffer byte offset to be divided
	// by 16 to get the constant buffer index and vice versa

	// At a minimum we want \n to be translated in the replace string,
	// which needs extended substitution processing to be enabled:
	options = PCRE2_SUBSTITUTE_EXTENDED;

	match_data = pcre2_match_data_create_from_pattern(regex, NULL);

	output_size = est_size = asm_text->length() + replace_copy.length() + 1024;
	buf = new PCRE2_UCHAR[output_size];
	rc = pcre2_substitute(regex,
		(PCRE2_SPTR)asm_text->c_str(), asm_text->length(), 0,
		options | PCRE2_SUBSTITUTE_OVERFLOW_LENGTH,
		match_data, NULL,
		(PCRE2_SPTR)replace_copy.c_str(), replace_copy.length(),
		buf, &output_size);

	if (rc == PCRE2_ERROR_NOMEMORY) {
		LogInfo("  NOTICE: regex replace requires a %u byte buffer\n", (unsigned)output_size);
		LogInfo("  NOTICE: We underestimated by %u bytes and have to start over\n", (unsigned)(output_size - est_size));
		LogInfo("  NOTICE: What kind of crazy are you doing to get down this code path?\n");
		LogInfo("  NOTICE: You didn't inject a matrix inverse or two in assembly did you?\n");
		LogInfo("  NOTICE: Once more, with passion!\n");

		delete[] buf;
		buf = new PCRE2_UCHAR[output_size];

		rc = pcre2_substitute(regex,
			(PCRE2_SPTR)asm_text->c_str(), asm_text->length(), 0,
			options, // No PCRE2_SUBSTITUTE_OVERFLOW_LENGTH this time
			match_data, NULL,
			(PCRE2_SPTR)replace_copy.c_str(), replace_copy.length(),
			buf, &output_size);
	}

	if (rc == 0)
		goto out_free;
	if (rc < 0) {
		log_pcre2_error_nonl(rc, "  WARNING: regex replace error");
		goto out_free;
	}

	*asm_text = (char*)buf;
	patch = true;

out_free:
	pcre2_match_data_free(match_data);
	delete[] buf;

	return patch;
}

void ShaderRegexGroup::apply_regex_patterns(std::string *asm_text, bool *match, bool *patch, UINT64 hash, const wchar_t* type)
{
	ShaderRegexPatterns::iterator i;
	ShaderRegexPattern *pattern;
	unsigned dcl_temps = 0;

	// Match defaults to true so that if there are no patterns we can still
	// apply the command list. Patch defaults to false because we don't
	// want to waste time re-assembling the shader if we didn't change it.
	*match = true;
	*patch = false;

	if (!temp_regs.empty())
		dcl_temps = get_dcl_temps(asm_text);

	for (i = patterns.begin(); i != patterns.end(); i++) {
		pattern = &i->second;

		if (pattern->do_replace)
			*match = *patch = pattern->patch(asm_text, &temp_regs, dcl_temps, hash, type, ini_section);
		else
			*match = pattern->matches(asm_text, hash, type, ini_section);

		if (!*match) {
			*patch = false;
			return;
		}
	}

	// Only update dcl_temps if we are patching:
	if (*patch && !temp_regs.empty())
		*patch = update_dcl_temps(asm_text, dcl_temps + temp_regs.size());

	// But we can update declarations even if we aren't doing a regex
	// replace in some cases, so long as the patterns all matched (e.g.
	// globally disable the driver stereo cb):
	if (!declarations.empty())
		*patch = insert_declarations(asm_text, &declarations) || *patch;
}

void ShaderRegexGroup::link_command_lists_and_filter_index(HackerShader *pShader)
{
	link_command_lists_and_filter_index(pShader->mHash, &pShader->mShaderOverride);
}
void ShaderRegexGroup::link_command_lists_and_filter_index(UINT64 shaderHash, ShaderOverride **ppShaderOverride)
{
	ShaderOverride *shader_override = NULL;
	wstring ini_section, ini_line;
	CommandList::Commands::reverse_iterator i;

	// Only link the command lists if we have something in ours to link in,
	// because this will create ShaderOverride sections for shaders that
	// don't already have one, adding more work in the draw calls.

	if (command_list.commands.empty() && post_command_list.commands.empty() && filter_index == FLT_MAX)
		return;

	if (*ppShaderOverride)
		shader_override = *ppShaderOverride;
	else {
		shader_override = &G->mShaderOverrideMap[shaderHash];
		*ppShaderOverride = shader_override;
	}

	// Initialise the ShaderOverride's command lists if they aren't already:
	if (shader_override->command_list.ini_section.empty()) {
		ini_section = command_list.ini_section + L".Match";
		shader_override->command_list.ini_section = ini_section;
		shader_override->post_command_list.ini_section = ini_section;
		shader_override->post_command_list.post = true;
	}

	// Set the filter index for partner filtering:
	if (shader_override->filter_index == FLT_MAX)
		shader_override->filter_index = filter_index;

	// If we have previously linked a command list (on any matched shader)
	// we will reuse the link command here, after checking that this
	// matched shader has not already been linked. Avoids the command lists
	// growing endlessly and eventually killing performance.
	if (link) {
		for (i = shader_override->command_list.commands.rbegin();
			i != shader_override->command_list.commands.rend(); i++) {
			if (*i == link)
				return;
		}
		shader_override->command_list.commands.push_back(link);
		if (post_link)
			shader_override->post_command_list.commands.push_back(post_link);
		return;
	}
	else if (post_link) {
		for (i = shader_override->post_command_list.commands.rbegin();
			i != shader_override->post_command_list.commands.rend(); i++) {
			if (*i == post_link)
				return;
		}
		shader_override->post_command_list.commands.push_back(post_link);
		return;
	}

	// This is the first shader this pattern has matched. Create a new
	// RunLinkedCommandList command and link it up:
	ini_line = L"[" + command_list.ini_section + L".Match] run = linked command list";

	if (!command_list.commands.empty())
		link = LinkCommandLists(&shader_override->command_list, &command_list, &ini_line);

	if (!post_command_list.commands.empty())
		post_link = LinkCommandLists(&shader_override->post_command_list, &post_command_list, &ini_line);
}


bool unlink_shader_regex_command_lists_and_filter_index(HackerShader *pShader)
{
	//ShaderOverride *shader_override = NULL;
	CommandList::Commands::iterator i, next;
	RunLinkedCommandList *link;
	bool ret = false;

	if (!pShader->mShaderOverride)
		return false;
	//auto shader_override_i = G->mShaderOverrideMap.find(shader_hash);
	//if (shader_override_i == G->mShaderOverrideMap.end())
		//return false;

	//shader_override = &shader_override_i->second;

	for (i = pShader->mShaderOverride->command_list.commands.begin(), next = i;
	    i != pShader->mShaderOverride->command_list.commands.end(); i = next) {
		next++;
		link = dynamic_cast<RunLinkedCommandList*>(i->get());
		if (link) {
			next = pShader->mShaderOverride->command_list.commands.erase(i);
			ret = true;
		}
	}

	for (i = pShader->mShaderOverride->post_command_list.commands.begin(), next = i;
	    i != pShader->mShaderOverride->post_command_list.commands.end(); i = next) {
		next++;
		link = dynamic_cast<RunLinkedCommandList*>(i->get());
		if (link) {
			next = pShader->mShaderOverride->post_command_list.commands.erase(i);
			ret = true;
		}
	}

	if (pShader->mShaderOverride->filter_index != pShader->mShaderOverride->backup_filter_index) {
		pShader->mShaderOverride->filter_index = pShader->mShaderOverride->backup_filter_index;
		ret = true;
	}

	return ret;
}
void unescape_string(std::string& string)
{
	std::string::size_type pos = 0;
	while ((pos = string.find_first_of("\\", pos)) != std::string::npos)
	{
		switch (string[pos + 1])
		{
		case 'n':
			string.replace(pos, 2, "\n");
			break;
		case 't':
			string.replace(pos, 2, "\t");
			break;
		case '\\':
			string.replace(pos, 2, "\\");
			break;
		case 'a':
			string.replace(pos, 2, "\a");
			break;
		case 'b':
			string.replace(pos, 2, "\b");
			break;
		case 'f':
			string.replace(pos, 2, "\f");
			break;
		case 'r':
			string.replace(pos, 2, "\r");
			break;
		case 'v':
			string.replace(pos, 2, "\v");
			break;
		case '\'':
			string.replace(pos, 2, "\\'");
			break;
		case '\"':
			string.replace(pos, 2, "\\\"");
			break;
		case '\?':
			string.replace(pos, 2, "\\?");
			break;
		}
		pos++;
	}
}
#define SHADER_REGEX_CACHE_VERSION 1
struct ShaderRegexCacheHeader {
	uint32_t version;
	uint32_t shader_regex_hash;
	uint32_t patched;
	uint32_t num_matches;
};

ShaderRegexCache load_shader_regex_cache(HackerShader *pShader, const wchar_t *shader_type, vector<byte> *bytecode, std::wstring *tagline, bool* pReLinkOverride, wchar_t *shader_cache_path, Geo11GPShaderCaches* pShaderCache)
{
	return load_shader_regex_cache(pShader->mHash, &pShader->mShaderOverride, shader_type, bytecode, tagline, pReLinkOverride, shader_cache_path, pShaderCache);
}
static ShaderRegexCache load_shader_regex_cache(UINT64 shaderHash, ShaderOverride** ppShaderOverride, const wchar_t* shader_type, vector<byte>* bytecode, std::wstring* tagline, bool* pReLinkOverride, Geo11GPShaderCaches* pShaderCache)
{
	ShaderRegexCache ret = ShaderRegexCache::NO_CACHE;
	ShaderRegexCacheHeader* header;
	ShaderRegexGroup* group;
	wchar_t path[MAX_PATH];
	uint32_t* match_ids;
	uint32_t i;

	std::vector<uint8_t> newDat;
	std::vector<uint8_t> newBin;
	const Geo11::ShaderCache* pCache = pShaderCache->GPShaderCacheDM->LookupByKey(shaderHash);
	const uint8_t* dat_data = nullptr;
	const uint8_t* bin_data = nullptr;
	DWORD dat_size = 0, bin_size = 0;
	if (pCache)
	{
		if (pCache->dat())
		{
			dat_size = pCache->dat()->size();
			dat_data = pCache->dat()->data();
		}
		if (pCache->bin()) {
			bin_size = pCache->bin()->size();
			bin_data = pCache->bin()->data();
		}
	}
	else {
		if (pShaderCache->GPShaderCacheDMLocal)
		{
			const Geo11Local::ShaderCache* pCacheLocal = pShaderCache->GPShaderCacheDMLocal->LookupByKey(shaderHash);
			if (pCacheLocal)
			{
				if (pCacheLocal->dat())
				{
					dat_size = pCacheLocal->dat()->size();
					dat_data = pCacheLocal->dat()->data();
				}
				if (pCacheLocal->bin()) {
					bin_size = pCacheLocal->bin()->size();
					bin_data = pCacheLocal->bin()->data();
				}
			}
		}
		if (dat_size == 0)
		{
			EnterCriticalSection(&pShaderCache->GPShaderCacheDMNewCS);
			auto it = pShaderCache->GPShaderCacheDMNew->find(shaderHash);
			if (it != pShaderCache->GPShaderCacheDMNew->end())
			{
				newDat = std::vector<uint8_t>(it->second.dat.data(), it->second.dat.data() + it->second.dat.size());
				newBin = std::vector<uint8_t>(it->second.bin.data(), it->second.bin.data() + it->second.bin.size());

				dat_size = it->second.dat.size();
				bin_size = it->second.bin.size();

				dat_data = newDat.data();
				bin_data = newBin.data();
			}
			LeaveCriticalSection(&pShaderCache->GPShaderCacheDMNewCS);
		}
	}

	if (dat_size < sizeof(ShaderRegexCacheHeader))
		goto out;

	header = (ShaderRegexCacheHeader*)dat_data;
	match_ids = (uint32_t*)(dat_data + sizeof(ShaderRegexCacheHeader));

	if (header->version != SHADER_REGEX_CACHE_VERSION
		|| header->shader_regex_hash != shader_regex_hash)
		goto out;

	if (dat_size != sizeof(ShaderRegexCacheHeader) + header->num_matches * sizeof(uint32_t))
		goto out;

	// num_matches may be 0, which means the ShaderRegex didn't match the
	// shader, but we cache it anyway to skip processing the shader again.
	// We don't really need any special handling for this case, since
	// returning MATCH will already skip that handling in the caller, but
	// we return a special value so the caller can log it appropriately.
	if (header->num_matches == 0) {
		ret = ShaderRegexCache::NO_MATCH;
		goto out;
	}

	for (i = 0; i < header->num_matches; i++) {
		// The ShaderRegex groups are sorted and since the cached hash
		// already matched the map should be identical to when the
		// cache was made, so we can use that to find the matching
		// groups without having to do an expensive lookup by name:
		if (match_ids[i] >= shader_regex_group_index.size())
			goto out;
		group = shader_regex_group_index[match_ids[i]];

		LogInfo("ShaderRegexCache: %S %016I64x matches [%S]\n", shader_type, shaderHash, group->ini_section.c_str());

		if (header->patched && tagline)
			tagline->append(std::wstring(L"[") + group->ini_section + std::wstring(L"]"));

		group->link_command_lists_and_filter_index(shaderHash, ppShaderOverride);
	}

	if (header->patched) {
		if (pReLinkOverride && *pReLinkOverride)
		{
			ret = ShaderRegexCache::PATCH;
			goto out;
		}
		bytecode->resize(bin_size);
		if (!bin_size)
			goto out;
		memcpy_s(bytecode->data(), bytecode->size(), bin_data, bin_size);
		ret = ShaderRegexCache::PATCH;
	}
	else
		ret = ShaderRegexCache::MATCH;

out:
	return ret;
}
ShaderRegexCache load_shader_regex_cache(UINT64 shaderHash, ShaderOverride **ppShaderOverride, const wchar_t * shader_type, vector<byte>* bytecode, std::wstring * tagline, bool* pReLinkOverride, wchar_t * shader_cache_path, Geo11GPShaderCaches* pShaderCache)
{
	if (pShaderCache->GPShaderCacheDM)
		return load_shader_regex_cache(shaderHash, ppShaderOverride, shader_type, bytecode, tagline, pReLinkOverride, pShaderCache);
	ShaderRegexCache ret = ShaderRegexCache::NO_CACHE;
	HANDLE meta_f = INVALID_HANDLE_VALUE;
	HANDLE bin_f = INVALID_HANDLE_VALUE;
	ShaderRegexCacheHeader *header;
	ShaderRegexGroup *group;
	wchar_t path[MAX_PATH];
	uint32_t *match_ids;
	DWORD size, size2;
	byte *buf = NULL;
	size_t suffix;
	uint32_t i;

	suffix = swprintf_s(path, MAX_PATH, L"%ls\\%016llx-%ls_regex.", shader_cache_path, shaderHash, shader_type);
	wcscpy_s(path + suffix, MAX_PATH - suffix, L"dat");
	meta_f = CreateFile(path, GENERIC_READ, FILE_SHARE_READ, 0, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
	if (meta_f == INVALID_HANDLE_VALUE)
		return ret;

	size = GetFileSize(meta_f, 0);
	if (size < sizeof(ShaderRegexCacheHeader))
		goto out;

	buf = new byte[size];

	if (!ReadFile(meta_f, buf, size, &size2, NULL) || size != size2)
		goto out;

	header = (ShaderRegexCacheHeader*)buf;
	match_ids = (uint32_t*)(buf + sizeof(ShaderRegexCacheHeader));

	if (header->version != SHADER_REGEX_CACHE_VERSION
		|| header->shader_regex_hash != shader_regex_hash)
		goto out;

	if (size != sizeof(ShaderRegexCacheHeader) + header->num_matches * sizeof(uint32_t))
		goto out;

	// num_matches may be 0, which means the ShaderRegex didn't match the
	// shader, but we cache it anyway to skip processing the shader again.
	// We don't really need any special handling for this case, since
	// returning MATCH will already skip that handling in the caller, but
	// we return a special value so the caller can log it appropriately.
	if (header->num_matches == 0) {
		ret = ShaderRegexCache::NO_MATCH;
		goto out;
	}

	for (i = 0; i < header->num_matches; i++) {
		// The ShaderRegex groups are sorted and since the cached hash
		// already matched the map should be identical to when the
		// cache was made, so we can use that to find the matching
		// groups without having to do an expensive lookup by name:
		if (match_ids[i] >= shader_regex_group_index.size())
			goto out;
		group = shader_regex_group_index[match_ids[i]];

		LogInfo("ShaderRegexCache: %S %016I64x matches [%S]\n", shader_type, shaderHash, group->ini_section.c_str());

		if (header->patched && tagline)
			tagline->append(std::wstring(L"[") + group->ini_section + std::wstring(L"]"));

		group->link_command_lists_and_filter_index(shaderHash, ppShaderOverride);
	}

	if (header->patched) {
		if (pReLinkOverride && *pReLinkOverride)
		{
			ret = ShaderRegexCache::PATCH;
			goto out;
		}
		wcscpy_s(path + suffix, MAX_PATH - suffix, L"bin");
		bin_f = CreateFile(path, GENERIC_READ, FILE_SHARE_READ, 0, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
		if (bin_f == INVALID_HANDLE_VALUE)
			goto out;
		size = GetFileSize(bin_f, 0);
		bytecode->resize(size);
		if (!size || !ReadFile(bin_f, bytecode->data(), size, &size2, NULL) || size != size2)
			goto out;
		ret = ShaderRegexCache::PATCH;
	}
	else
		ret = ShaderRegexCache::MATCH;

out:
	if (buf)
		delete[] buf;
	if (bin_f != INVALID_HANDLE_VALUE)
		CloseHandle(bin_f);
	if (meta_f != INVALID_HANDLE_VALUE)
		CloseHandle(meta_f);
	return ret;
}
static void save_shader_regex_cache_meta(UINT64 hash, const wchar_t* shader_type, vector<uint32_t>* match_ids,
	bool patched, std::string* asm_text, std::wstring* tagline, Geo11GPShaderCaches* pShaderCache)
{
	ShaderRegexCacheHeader header;
	if ((!G->CACHE_SHADERS && G->shader_regex_patch_mode < 2 && !G->EXPORT_FIXED))
		return;

	if (G->CACHE_SHADERS || G->shader_regex_patch_mode > 1) {
		// TODO: When we have a condition field in ShaderRegex: The evaluations
		// of *all* valid conditions (not just those matched) must qualify the
		// cache, either by encoding them in the filename or extending the
		// metadata format.

		// Make sure there isn't an old stale .bin file *before* writing the
		// new metadata to make sure it can't be loaded by mistake. If we can't
		// remove it (e.g. another thread is currently reading it or permission
		// issues) it's better not to update the cache at all:
		header.version = SHADER_REGEX_CACHE_VERSION;
		header.shader_regex_hash = shader_regex_hash;
		header.patched = patched;
		header.num_matches = (uint32_t)match_ids->size();

		std::vector<uint8_t> data = std::vector<uint8_t>(sizeof(ShaderRegexCacheHeader) + (header.num_matches * sizeof(uint32_t)), 0);
		memcpy_s(data.data(), sizeof(ShaderRegexCacheHeader), &header, sizeof(ShaderRegexCacheHeader));
		memcpy_s(data.data() + sizeof(ShaderRegexCacheHeader), (header.num_matches * sizeof(uint32_t)), match_ids->data(), (header.num_matches * sizeof(uint32_t)));

		EnterCriticalSection(&pShaderCache->GPShaderCacheDMNewCS);
		G->GP.GPShaderCacheDMDirty.store(true);
		(*pShaderCache->GPShaderCacheDMNew)[hash].dat = data;
		LeaveCriticalSection(&pShaderCache->GPShaderCacheDMNewCS);
	}
}
static bool apply_shader_regex_groups(std::string* asm_text, const wchar_t* shader_type, std::string* shader_model, UINT64 shaderHash, ShaderOverride** ppShaderOverride, std::wstring* tagline, Geo11GPShaderCaches* pShaderCache, bool* all_dm)
{
	ShaderRegexGroups::iterator i;
	ShaderRegexGroup* group;
	bool patched = false;
	bool match, patch;
	vector<uint32_t> match_ids;
	uint32_t j;

	if (*shader_model == std::string("bin")) {
		// This will update the data structure, because we may as well
		// - it will save effort if we have to redo this again later.
		if (!get_shader_model(asm_text, shader_model))
			return false;
	}

	for (i = shader_regex_groups.begin(), j = 0; i != shader_regex_groups.end(); i++, j++) {
		group = &i->second;
		// FIXME: Don't even disassemble if the shader model isn't in
		// any of the regex groups and we aren't applying any other
		// forms of deferred patches
		if (!group->shader_models.count(*shader_model))
			continue;

		group->apply_regex_patterns(asm_text, &match, &patch, shaderHash, shader_type);
		if (!match)
			continue;

		if (!group->direct_mode)
			*all_dm = false;

		LogInfo("ShaderRegex: %s %016I64x matches [%S]\n", shader_model->c_str(), shaderHash, group->ini_section.c_str());
		patched = patched || patch;
		match_ids.push_back(j);

		if (patch && tagline)
			tagline->append(std::wstring(L"[") + group->ini_section + std::wstring(L"]"));

		if (ppShaderOverride)
			group->link_command_lists_and_filter_index(shaderHash, ppShaderOverride);
	}

	// We save the cache metadata even if we didn't match anything. That
	// way we can skip checking for a match next time when we know there
	// won't be any. This only saves the metadata - the caller will use
	// save_shader_regex_cache_bin to save the assembled binary.
	save_shader_regex_cache_meta(shaderHash, shader_type, &match_ids, patched, asm_text, tagline, pShaderCache);

	return patched;
}
static void save_shader_regex_cache_meta(UINT64 hash, const wchar_t *shader_type, vector<uint32_t> *match_ids,
		bool patched, std::string *asm_text, std::wstring *tagline, wchar_t *shader_cache_path)
{
	ShaderRegexCacheHeader header;
	wchar_t path[MAX_PATH];
	FILE *f = NULL;
	size_t suffix;

	if (!shader_cache_path[0] || (!G->CACHE_SHADERS && G->shader_regex_patch_mode < 2 && !G->EXPORT_FIXED))
		return;

	suffix = swprintf_s(path, MAX_PATH, L"%ls\\%016llx-%ls_regex.", shader_cache_path, hash, shader_type);

	if (G->CACHE_SHADERS || G->shader_regex_patch_mode > 1) {
		// TODO: When we have a condition field in ShaderRegex: The evaluations
		// of *all* valid conditions (not just those matched) must qualify the
		// cache, either by encoding them in the filename or extending the
		// metadata format.

		// Make sure there isn't an old stale .bin file *before* writing the
		// new metadata to make sure it can't be loaded by mistake. If we can't
		// remove it (e.g. another thread is currently reading it or permission
		// issues) it's better not to update the cache at all:
		wcscpy_s(path+suffix, MAX_PATH-suffix, L"bin");
		if (!DeleteFile(path) && GetLastError() != ERROR_FILE_NOT_FOUND)
			return;

		wcscpy_s(path+suffix, MAX_PATH-suffix, L"dat");
		wfopen_ensuring_access(&f, path, L"wb");
		if (!f)
			return;

		header.version = SHADER_REGEX_CACHE_VERSION;
		header.shader_regex_hash = shader_regex_hash;
		header.patched = patched;
		header.num_matches = (uint32_t)match_ids->size();
		fwrite(&header, 1, sizeof(ShaderRegexCacheHeader), f);
		fwrite(match_ids->data(), sizeof(uint32_t), match_ids->size(), f);

		fclose(f);
	}

	if (G->EXPORT_FIXED) {
		wcscpy_s(path+suffix, MAX_PATH-suffix, L"txt");
		if (patched) {
			wfopen_ensuring_access(&f, path, L"wb");
			if (!f) {
				LogInfo("  Error storing ShaderRegex assembly to %S\n", path);
				return;
			}

			fprintf_s(f, "%S\n", tagline->c_str());
			fwrite(asm_text->c_str(), 1, asm_text->size(), f);

			fclose(f);
			LogInfo("  Storing ShaderRegex assembly to %S\n", path);
		} else {
			if (DeleteFile(path))
				LogInfo("  Removed stale ShaderRegex assembly file %S\n", path);
		}
	}
}

void save_shader_regex_cache_bin(UINT64 hash, const wchar_t *shader_type, const void* bytecode, SIZE_T bytecode_size, wchar_t *shader_cache_path)
{
	wchar_t path[MAX_PATH];
	FILE *f = NULL;

	if ((!G->CACHE_SHADERS && G->shader_regex_patch_mode < 2) || !shader_cache_path[0])
		return;

	swprintf_s(path, MAX_PATH, L"%ls\\%016llx-%ls_regex.bin", shader_cache_path, hash, shader_type);

	wfopen_ensuring_access(&f, path, L"wb");
	if (!f)
		return;
	fwrite(bytecode, 1, bytecode_size, f);
	fclose(f);
}

void save_shader_regex_cache_bin(UINT64 hash, const wchar_t* shader_type, const void* bytecode, SIZE_T bytecode_size, Geo11GPShaderCaches* pShaderCache)
{
	if ((!G->CACHE_SHADERS && G->shader_regex_patch_mode < 2))
		return;
	EnterCriticalSection(&pShaderCache->GPShaderCacheDMNewCS);
	G->GP.GPShaderCacheDMDirty.store(true);
	(*pShaderCache->GPShaderCacheDMNew)[hash].bin = std::vector<uint8_t>((uint8_t*)bytecode, (uint8_t*)bytecode + bytecode_size);
	LeaveCriticalSection(&pShaderCache->GPShaderCacheDMNewCS);
}

bool apply_shader_regex_groups(std::string *asm_text, const wchar_t *shader_type, std::string *shader_model, HackerShader *pShader, std::wstring *tagline, wchar_t *shader_cache_path, Geo11GPShaderCaches* pShaderCache, bool *all_dm)
{
	return apply_shader_regex_groups(asm_text, shader_type, shader_model, pShader->mHash, &pShader->mShaderOverride, tagline, shader_cache_path, pShaderCache, all_dm);
}
struct to_patch
{
	to_patch(unsigned int id, unsigned int to, std::string replace, ShaderRegexTemps* temp_regs) : id(id), to(to), replace(replace), temp_regs(temp_regs) {};
	unsigned int id;
	unsigned int to;
	std::string replace;
	ShaderRegexTemps *temp_regs;
};

bool apply_shader_regex_groups(std::string * asm_text, const wchar_t * shader_type, std::string * shader_model, UINT64 shaderHash, ShaderOverride **ppShaderOverride, std::wstring * tagline, wchar_t * shader_cache_path, Geo11GPShaderCaches* pShaderCache, bool * all_dm)
{
	if (pShaderCache->GPShaderCacheDM)
		return apply_shader_regex_groups(asm_text, shader_type, shader_model, shaderHash, ppShaderOverride, tagline, pShaderCache, all_dm);
	
	return apply_shader_regex_groups(asm_text, shader_type, shader_model, shaderHash, ppShaderOverride, tagline, shader_cache_path, all_dm);
}

bool apply_shader_regex_groups(std::string* asm_text, const wchar_t* shader_type, std::string* shader_model, UINT64 shaderHash, ShaderOverride** ppShaderOverride, std::wstring* tagline, wchar_t* shader_cache_path, bool* all_dm)
{
	ShaderRegexGroups::iterator i;
	ShaderRegexGroup* group;
	bool patched = false;
	bool match, patch;
	vector<uint32_t> match_ids;
	uint32_t j;

	if (*shader_model == std::string("bin")) {
		// This will update the data structure, because we may as well
		// - it will save effort if we have to redo this again later.
		if (!get_shader_model(asm_text, shader_model))
			return false;
	}

	for (i = shader_regex_groups.begin(), j = 0; i != shader_regex_groups.end(); i++, j++) {
		group = &i->second;
		// FIXME: Don't even disassemble if the shader model isn't in
		// any of the regex groups and we aren't applying any other
		// forms of deferred patches
		if (!group->shader_models.count(*shader_model))
			continue;

		group->apply_regex_patterns(asm_text, &match, &patch, shaderHash, shader_type);
		if (!match)
			continue;

		if (!group->direct_mode)
			*all_dm = false;

		LogInfo("ShaderRegex: %s %016I64x matches [%S]\n", shader_model->c_str(), shaderHash, group->ini_section.c_str());
		patched = patched || patch;
		match_ids.push_back(j);

		if (patch && tagline)
			tagline->append(std::wstring(L"[") + group->ini_section + std::wstring(L"]"));

		if (ppShaderOverride)
			group->link_command_lists_and_filter_index(shaderHash, ppShaderOverride);
	}

	// We save the cache metadata even if we didn't match anything. That
	// way we can skip checking for a match next time when we know there
	// won't be any. This only saves the metadata - the caller will use
	// save_shader_regex_cache_bin to save the assembled binary.
	save_shader_regex_cache_meta(shaderHash, shader_type, &match_ids, patched, asm_text, tagline, shader_cache_path);

	return patched;
}
