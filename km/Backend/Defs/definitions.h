#pragma once
#include <ntddk.h>

typedef enum _SYSTEM_INFORMATION_CLASS {
	SystemModuleInformation = 11,
} SYSTEM_INFORMATION_CLASS;

typedef NTSTATUS(NTAPI* ZWQUERYSYSTEMINFORMATION)(
	IN SYSTEM_INFORMATION_CLASS SystemInformationClass,
	IN OUT PVOID SystemInformation,
	IN ULONG SystemInformationLength,
	OUT PULONG ReturnLength OPTIONAL
	);

// pfn 
struct cache {
	uintptr_t a;
	ULONG64 v;
};

extern cache c1[512], c2[512], c3[512], c4[512];

extern "C" {
	NTSTATUS NTAPI PsLookupProcessByProcessId(HANDLE ProcessId, PEPROCESS* Process);
	PVOID NTAPI PsGetProcessSectionBaseAddress(PEPROCESS Process);
	NTSTATUS NTAPI ZwQuerySystemInformation(SYSTEM_INFORMATION_CLASS systemInformationClass, PVOID systemInformation, ULONG systemInformationLength, PULONG returnLength);
	NTSTATUS NTAPI MmCopyVirtualMemory(PEPROCESS SourceProcess, PVOID SourceAddress, PEPROCESS TargetProcess, PVOID TargetAddress, SIZE_T BufferSize, KPROCESSOR_MODE PreviousMode, PSIZE_T ReturnSize);
}

// comms 
#define BOX_VA      0x000000006FD00000ULL
#define BOX_SIZE    0x1000

#define S_IDLE     0
#define S_REQ      1
#define S_DONE     2
#define S_ERR      3
#define S_INIT     0xACE0ACE0
#define S_ACK      0xACE1ACE1

#define C_READ     1
#define C_BASE     3

#pragma pack(push, 1)
typedef struct _box_t {
	volatile UINT32 s;    // status
	volatile UINT32 c;    // cmd
	volatile UINT32 p;    // pid
	volatile UINT32 e;    // err
	volatile UINT64 a;    // addr
	volatile UINT64 sz;   // size
	volatile UINT64 r;    // res
	volatile UINT32 w;    // writing (unused f now)
	volatile UINT32 rsv; 
	volatile UINT8  d[BOX_SIZE - 48]; 
} box_t, *pbox_t;
#pragma pack(pop)

extern PVOID      g_thr;
extern UINT64     g_pa;
extern UINT64     g_cr3;
extern HANDLE     g_pid;
extern BOOLEAN    g_run;

NTSTATUS init_c();
void     stop_c();
