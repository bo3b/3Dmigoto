#include "FPSMonitor.h"
#include <wrl.h>
#include <algorithm>
#include "globals.h"
static LARGE_INTEGER start_time;
static unsigned start_frame_no;
std::wstring FPSText;
//bool FPSShow = true;
void updateFPS()
{
	static LARGE_INTEGER freq = { 0 };
	LARGE_INTEGER end_time, collection_duration;
	unsigned frames = G->frame_no - start_frame_no;
	wchar_t buf[256];

	/*if (!G->show_fps_monitor) {
		FPSText = L"";
		return;
	}*/
	
	QueryPerformanceCounter(&end_time);
	if (!freq.QuadPart)
		QueryPerformanceFrequency(&freq);

	// Safety - in case of zero frequency avoid divide by zero:
	if (!freq.QuadPart)
		return;

	collection_duration.QuadPart = (end_time.QuadPart - start_time.QuadPart) * 1000000.0f / freq.QuadPart;
	if (collection_duration.QuadPart < G->fps_monitor_interval)
		return;

	if (frames && collection_duration.QuadPart) {
		//_snwprintf_s(buf, ARRAYSIZE(buf), _TRUNCATE,
			//L"%.1ffps", frames * 1000000.0 / collection_duration.QuadPart);
		_snwprintf_s(buf, ARRAYSIZE(buf), _TRUNCATE,
			L"%.0f", round(frames * 1000000.0 / collection_duration.QuadPart));
		FPSText = buf;
		//Profiling::text = buf;

		/*switch (Profiling::mode) {
		case Profiling::Mode::SUMMARY:
			update_txt_summary(collection_duration, freq, frames);
			break;
		case Profiling::Mode::TOP_COMMAND_LISTS:
			update_txt_command_lists(collection_duration, freq, frames);
			break;
		case Profiling::Mode::TOP_COMMANDS:
			update_txt_commands(collection_duration, freq, frames);
			break;
		case Profiling::Mode::CTO_WARNING:
			update_txt_cto_warning();
			break;
		}*/
	}

	// Restart profiling for the next time interval:
	start_frame_no = G->frame_no;
	QueryPerformanceCounter(&start_time);
}
