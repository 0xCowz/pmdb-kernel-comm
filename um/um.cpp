#include "memory.h"

int main() {
	c_box m;

	printf("[*] init... ");

	if (!m.init()) 
	{ 
		printf("FAILED (check driver)\n"); 
		Sleep(3000); 
		return 1; 
	}

	printf("OK\n");

	m.attach(L"notepad.exe");

	uintptr_t b = m.get_base();

	if (!b) 
	{
		printf("[!] base failed\n"); 
		Sleep(3000); 
		return 1; 
	}

	printf("[+] base: %p\n", (void*)b);

	uint16_t sig = m.read<uint16_t>(b);

	printf("[+] sig: %x (should be 5a4d)\n", sig);

	printf("\n[+] done.");

	getchar();
	return 0;
}
