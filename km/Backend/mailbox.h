#pragma once
#include "Defs/definitions.h"

// copying shit 
static NTSTATUS copy_m(PEPROCESS src_p, PVOID src_a, PEPROCESS tgt_p, PVOID tgt_a, SIZE_T sz) {
	SIZE_T r;
	return MmCopyVirtualMemory(src_p, src_a, tgt_p, tgt_a, sz, KernelMode, &r);
}

// finding our process
static NTSTATUS find_p() {
	PEPROCESS cur_p = PsGetCurrentProcess();
	for (ULONG pid = 4; pid < 0x40000; pid += 4) {
		PEPROCESS p = NULL;
		if (!NT_SUCCESS(PsLookupProcessByProcessId((HANDLE)(ULONG_PTR)pid, &p))) continue;

		UINT32 sig = 0;
		if (NT_SUCCESS(copy_m(p, (PVOID)BOX_VA, cur_p, &sig, sizeof(sig))) && sig == S_INIT) {
			g_pid = (HANDLE)(ULONG_PTR)pid;
			g_pa = BOX_VA; // using VA
			
			UINT32 ack = S_ACK;
			copy_m(cur_p, &ack, p, (PVOID)BOX_VA, sizeof(ack));
			
			ObDereferenceObject(p);
			return 0;
		}
		ObDereferenceObject(p);
	}
	return 0xc0000001;
}

// dispatch 
static void dispatch(box_t* b) {
	NTSTATUS s = 0xc0000001;
	if (b->c == C_READ) {
		PEPROCESS p = NULL;
		if (NT_SUCCESS(PsLookupProcessByProcessId((HANDLE)(ULONG_PTR)b->p, &p))) {
			s = copy_m(p, (PVOID)b->a, PsGetCurrentProcess(), (PVOID)b->d, (SIZE_T)b->sz);
			ObDereferenceObject(p);
		}
	} else if (b->c == C_BASE) {
		PEPROCESS p = NULL;
		if (NT_SUCCESS(PsLookupProcessByProcessId((HANDLE)(ULONG_PTR)b->p, &p))) {
			b->r = (ULONGLONG)PsGetProcessSectionBaseAddress(p);
			ObDereferenceObject(p);
			s = b->r ? 0 : 0xc0000001;
		}
	}
	b->e = (UINT32)s;
}

// bypass eac stackwalk
extern "C" PVOID PsDereferenceKernelStack;
static ULONG get_off() {
	static ULONG o = 0;
	if (!o && PsDereferenceKernelStack) {
		__try { o = *(ULONG*)((PUCHAR)&PsDereferenceKernelStack + 0x10); } __except(1) { o = 0; }
	}
	return o;
}

// main loop 
static VOID t_loop(PVOID ctx) {
	UNREFERENCED_PARAMETER(ctx);
	box_t* lb = (box_t*)ExAllocatePoolWithTag(NonPagedPool, BOX_SIZE, 'skid');
	if (!lb) { g_run = 0; PsTerminateSystemThread(0); return; }

	PVOID thr = KeGetCurrentThread();
	
	ULONG off = get_off();
	ULONG ostack = 0;
	if (off) {
		ostack = *(ULONG*)((PUCHAR)thr + off);
		*(ULONG*)((PUCHAR)thr + off) = 0;
	}
	
	UINT32* flags = (UINT32*)((PUCHAR)thr + 0x74);
	UINT32 orig_flags = *flags;
	*flags &= ~(1 << 10); 

	while (g_run) {
		if (!g_pid) {
			find_p();
		} else {
			PEPROCESS p = NULL;
			if (!NT_SUCCESS(PsLookupProcessByProcessId(g_pid, &p))) { g_pid = 0; continue; }
			
			UINT32 s = 0;
			if (NT_SUCCESS(copy_m(p, (PVOID)g_pa, PsGetCurrentProcess(), &s, sizeof(s)))) {
				if (s == S_REQ) {
					// little delay 
					LARGE_INTEGER d; d.QuadPart = -100; KeDelayExecutionThread(KernelMode, FALSE, &d);

					if (NT_SUCCESS(copy_m(p, (PVOID)g_pa, PsGetCurrentProcess(), lb, BOX_SIZE))) {
						dispatch(lb);
						lb->s = S_DONE;
						copy_m(PsGetCurrentProcess(), lb, p, (PVOID)g_pa, BOX_SIZE);
					}
				} else if (s == S_INIT) {
					UINT32 ack = S_ACK;
					copy_m(PsGetCurrentProcess(), &ack, p, (PVOID)g_pa, sizeof(ack));
				}
			} else { g_pid = 0; }
			ObDereferenceObject(p);
		}
		LARGE_INTEGER i;
		i.QuadPart = -(LONGLONG)((g_pid ? 1 : 100) * 10000);
		KeDelayExecutionThread(KernelMode, FALSE, &i);
	}
	
	if (off) *(ULONG*)((PUCHAR)thr + off) = ostack;
	*flags = orig_flags;

	ExFreePoolWithTag(lb, 'skid');
	PsTerminateSystemThread(0);
}

NTSTATUS init_c() {
	g_pid = 0; g_run = 1;
	HANDLE h;
	NTSTATUS s = PsCreateSystemThread(&h, THREAD_ALL_ACCESS, NULL, NULL, NULL, t_loop, NULL);
	if (NT_SUCCESS(s)) {
		ObReferenceObjectByHandle(h, THREAD_ALL_ACCESS, NULL, KernelMode, &g_thr, NULL);
		ZwClose(h);
	}
	return s;
}

void stop_c() {
	if (!g_run) return;
	g_run = 0;
	if (g_thr) {
		KeWaitForSingleObject(g_thr, Executive, KernelMode, FALSE, NULL);
		ObDereferenceObject(g_thr);
		g_thr = NULL;
	}
}
