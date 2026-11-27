# LS-03 dependency matrix — full `ls -la` with owner/group names

Status: LS-03A/B implemented and QEMU-verified on 2026-11-15; remaining LS-03C–G pending.
Canonical local utility directory: `O:\local\coreutil\src\ls\`.
Blackjack build currently compiles `O:\x86-64-exemplar\userland\ls.c`; keep the two implementations synchronized until the Makefile is explicitly migrated.

## What is already present
- `getdents64` syscall **217** and libc wrapper: enumerates directory entries with inode number, name and type.
- `open` **2**, `read` **0**, `close` **3**: sufficient for reading `/etc/passwd` and `/etc/group`.
- `stat` **4** (Blackjack's existing ABI, not Linux x86-64's standard `stat` syscall number), with libc `stat()` and a `struct stat` carrying inode, mode, nlink, uid, gid, size, blocks, timestamps.
- `write` **1**: output. `chdir` **80** and `getcwd` **79**: existing relative path support.
- `-a`, `-x`, `-1` accepted in current x86-64 ls. **`-l` currently means one filename per line, not a real long listing.**

## Required dependency order

| ID | Layer | Work | Syscall | State |
|---|---|---|---|---|
| LS-03A | EXT2 inode | Read real `i_mode`, `i_uid`, `i_gid`, `i_links_count`, `i_size`, `i_blocks`, `i_mtime` (and inode number) | None: kernel EXT2 code | **PASS** |
| LS-03B | VFS | Return actual EXT2 inode fields in `vfs_stat`; retain appropriate synthetic metadata for `/dev` | Existing **4** | **PASS**; uncached EXT2 stat, synthetic `/dev` retained |
| LS-03C | libc | Confirm `struct stat` layout matches `bj_stat_t`; validate `stat()` on files, dirs, missing paths and relative paths | Existing **4** | Interface exists; metadata fidelity missing |
| LS-03D | image | Install real text `/etc/passwd` and `/etc/group`, with at least `root:x:0:0:...` and `root:x:0:`; decide intended owners | No new syscall | Files not provisioned in current Guppy image script |
| LS-03E | libc | Implement bounded `getpwuid(uid)` and `getgrgid(gid)` (or private lookup helpers initially), parsing colon-delimited databases; numeric fallback for unknown IDs | Existing **2,0,3** | Missing |
| LS-03F | ls | Implement long format: type/permissions, nlink, owner, group, size, mtime, name; `-a` controls dot entries; `-1` only controls layout | Existing **217,4,2,0,3,1** | Missing |
| LS-03G | tests | Test `ls -la /bin`, `ls -la /etc`, `ls -lan /bin` (numeric owner/group optional), unknown UID/GID fallback, file/dir mode and time, `-ax` regression | No new syscall | Missing |

## Syscalls not required for read-only `ls -la`
- **No `getpwuid` or `getgrgid` syscall**: these are libc routines that read files.
- **No `getuid`/`getgid` syscall** to display a *file's* owner: UID/GID come from `stat`. Process identity syscalls become useful later for `id`, `whoami`, login, permissions.
- **No `lstat` required initially** while symbolic links are unsupported. Add an `lstat` or `fstatat` equivalent when symlinks are implemented; otherwise `ls -l` cannot reliably show symlink metadata.
- **No `fstat` required** for a simple path-based implementation, though it is valuable for race-resistant future designs.
- **No `getdents` extension required**: entry inode/name/type already supplied.

## ABI and behavior details
- Kernel syscall **4** currently routes `vfs_stat`; its number is Blackjack-specific. Do not silently substitute a host Linux syscall number.
- Read real inode metadata *from the inode table*, not `dirent.d_type`. `d_type` does not carry ownership or permissions.
- `/dev` is a synthetic mount; device-node metadata must be handled separately.
- `stat` follows paths. For each entry join parent directory + name safely; support relative and absolute operands, `.`, `..`; ensure bounded buffers and sensible errors.
- Parse `/etc/passwd`: name:password:uid:gid:gecos:home:shell. Parse `/etc/group`: name:password:gid:members. Never read `/etc/shadow` for name resolution.
- Unknown IDs display decimal numeric UID/GID; do not fail the directory listing.
- Timestamp rendering can initially use a compact UTC formatter in ls; existing RTC `time()` syscall **201** is not necessary to read file mtime.
- Verify `st_blocks` units (512-byte sectors) and correct `st_blksize` (EXT2 block size); ensure inode mode contains the type bits and permissions.
- The current bounded VFS path cache (`EXT_NODES=8`) may run out while `ls -l` stats many entries; fix cache lifecycle or provide an uncached `vfs_stat` path before acceptance.
- Current directory enumeration is disk-backed; preserve `ls -ax` and `ls -1` behavior.

## Proposed acceptance
1. `make ls02-smoke` still passes.
2. New `make ls03-smoke` boots QEMU and runs `ls -la /bin` and `ls -la /etc`; verify `root root` for root-owned inodes, real modes/sizes, and dot entries.
3. Validate a nonzero UID/GID sample and unknown-ID numeric fallback (fixture or controlled image edit).
4. Guppy `fsck.ext2` reports 0 errors after provisioning account files.
5. Document tests and migrate the authoritative ls source into the folder with one clear build path; avoid divergent copies.

## Explicit scope
This document is a dependency inventory, **not** a claim that full `ls -la` is implemented.
