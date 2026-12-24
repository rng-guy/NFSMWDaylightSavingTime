
// Compatibility checks -----------------------------------------------------------------------------------------------------------------------------

#ifndef _MSC_VER
#error "DST requires MSVC."

#elif (_MSC_VER < 1930)
#error "DST requires Visual Studio 2022 or newer."

#elif ((not defined(_WIN32)) or defined(_WIN64))
#error "DST requires 32-bit Windows."

#elif ((not defined(_MSVC_LANG)) or (_MSVC_LANG < 202002L))
#error "DST requires C++20 or newer."

#endif





// Project includes ---------------------------------------------------------------------------------------------------------------------------------

#include <Windows.h>

#include "Headers/MemoryTools.hpp"





// Aliases ------------------------------------------------------------------------------------------------------------------------------------------

using MemoryTools::address;

using MemoryTools::AsReference;
using MemoryTools::AsFunction;





// Auxiliary functions ------------------------------------------------------------------------------------------------------------------------------

[[nodiscard]] float __stdcall GetScaledTimeDelta(const float dT)
{
	const auto IsPaused = AsFunction<bool __cdecl ()>(0x468390);
	if (IsPaused()) return 0.f; // do not progress time of day

	const address simSystem = AsReference<address>(0x9885E0);
	if (not simSystem) return dT; // unknown time scale

	return AsReference<float>(simSystem + 0x24) * dT;
}





// Assembly detours ---------------------------------------------------------------------------------------------------------------------------------

// Updates time of day, accounting for pausing and the Speedbreaker's time dilation
ASSEMBLY_DETOUR(TimeOfDayUpdate, /* begin = */ 0x7693AF, /* end = */ 0x7693B6)
{
	__asm
	{
		sub esp, 0x4

		fstp dword ptr [esp] // dT
		call GetScaledTimeDelta

		mov ecx, dword ptr [esi + 0x4] // restore value

		// Execute original code and resume
		fadd dword ptr [esi + 0x8]
		fst dword ptr [esp + 0x18]

		EXIT_ASSEMBLY_DETOUR(TimeOfDayUpdate)
	}
}





// DLL hook boilerplate -----------------------------------------------------------------------------------------------------------------------------

BOOL WINAPI DllMain
(
	const HINSTANCE hinstDLL,
	const DWORD     fdwReason,
	const LPVOID    lpvReserved
) {
	if (fdwReason != DLL_PROCESS_ATTACH)         return true;
	if (not MemoryTools::IsEntryPoint(0x7C4040)) return false;

	PATCH_ASSEMBLY_DETOUR(TimeOfDayUpdate);

	return true;
}