#include "Backend/mailbox.h"

#pragma data_seg(".data")
PVOID g_thr = nullptr;
UINT64 g_pa = 0;
UINT64 g_cr3 = 0;
HANDLE g_pid = nullptr;
BOOLEAN g_run = FALSE;

cache c1[512] = { 0 };
cache c2[512] = { 0 };
cache c3[512] = { 0 };
cache c4[512] = { 0 };
#pragma data_seg()

NTSTATUS DriverEntry(_In_ PDRIVER_OBJECT DriverObject, _In_ PUNICODE_STRING RegistryPath)
{
	UNREFERENCED_PARAMETER(DriverObject);
	UNREFERENCED_PARAMETER(RegistryPath);

	// init
	return init_c();
}
