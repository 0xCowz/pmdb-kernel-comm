# pmdb-kernel-comm
km/um communication using mailbox

This kernel driver is a good base for GH, made it for fun, it has an pmdb communication (physical memory data mailbox), which is pretty strong against good AC's as EAC.
Way less detectable than IOCTL, basic shared mem, socket, but it has to be enhanced to be perfect.

- Its actually hitting the KTHREAD structure at offset 0x74 to flip the SystemThread
- Also its zeroing out the stack reference via PsDereferenceKernelStack so when EAC tries to walk your thread to see if it started in unsigned memory, the walk returns null.

Note: It actually include read mem, get base addr, and your own funcs.

discord: shelovescowz

<img width="796" height="178" alt="image" src="https://github.com/user-attachments/assets/c3d1ef5c-baba-4836-8d24-d9ac8f1a1af2" />
