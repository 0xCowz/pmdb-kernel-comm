#pragma once
#include <Windows.h>
#include <iostream>
#include <tlhelp32.h>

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
	volatile UINT32 s;
	volatile UINT32 c;
	volatile UINT32 p;
	volatile UINT32 e;
	volatile UINT64 a;
	volatile UINT64 sz;
	volatile UINT64 r;
	volatile UINT32 w;
	volatile UINT32 rsv;
	volatile UINT8  d[BOX_SIZE - 48];
} box_t, * pbox_t;
#pragma pack(pop)

class c_box {
private:
	pbox_t b = nullptr;
	DWORD p = 0;

	DWORD find_p(const wchar_t* n) {
		DWORD id = 0;
		HANDLE s = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
		if (s != INVALID_HANDLE_VALUE) {
			PROCESSENTRY32W e; e.dwSize = sizeof(e);
			if (Process32FirstW(s, &e)) {
				do { if (!_wcsicmp(e.szExeFile, n)) { id = e.th32ProcessID; break; } } while (Process32NextW(s, &e));
			}
			CloseHandle(s);
		}
		return id;
	}

public:
	bool init() {
		b = (pbox_t)VirtualAlloc((LPVOID)BOX_VA, BOX_SIZE, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
		if (!b) return false;
		VirtualLock(b, BOX_SIZE);

		b->s = S_INIT;
		while (b->s == S_INIT) Sleep(10);
		return b->s == S_ACK;
	}

	void attach(const wchar_t* n) { p = find_p(n); }

	uintptr_t get_base() {
		if (!b || !p) return 0;
		b->p = p; b->c = C_BASE; b->s = S_REQ;
		while (b->s == S_REQ) Sleep(1);
		return (uintptr_t)b->r;
	}

	bool read_raw(uintptr_t a, void* buf, size_t sz) {
		if (!b || !p) return false;
		b->p = p; b->a = a; b->sz = (UINT64)sz; b->c = C_READ; b->s = S_REQ;
		while (b->s == S_REQ) Sleep(1);
		if (b->s == S_DONE) { memcpy(buf, (void*)b->d, sz); return true; }
		return false;
	}

	template<typename T> T read(uintptr_t a) { T r; read_raw(a, &r, sizeof(T)); return r; }
};