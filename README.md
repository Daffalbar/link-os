# LINK OS

**LINK OS** adalah proyek pengembangan sistem operasi sederhana berbasis arsitektur x86_64 yang dikembangkan sebagai proyek akademik mata kuliah Sistem Operasi.

Proyek ini bertujuan untuk memahami cara kerja sistem operasi dari tingkat dasar, mulai dari proses booting, pengelolaan memori, penanganan input perangkat keras, hingga manajemen proses dan sinkronisasi.

Saat ini, LINK OS masih berada pada tahap awal pengembangan. Kernel sudah berhasil melakukan booting melalui Limine Bootloader dan menyediakan terminal teks, input keyboard PS/2, serta shell dasar.

---

## Project Status

<kbd>Early Development</kbd>

| Komponen | Status |
|---|---|
| Project structure | Selesai |
| Limine bootloader integration | Selesai |
| Kernel compilation | Selesai |
| Bootable ISO generation | Selesai |
| Booting with QEMU | Berhasil |
| Framebuffer initialization | Berhasil |
| Text renderer | Versi dasar |
| Keyboard driver | Versi dasar |
| Command-line shell | Versi dasar |
| Memory management | Belum |
| Process management | Belum |
| Synchronization | Belum |
| RAM filesystem | Belum |

## Technology Stack

- **Architecture:** x86_64
- **Programming Language:** C++20
- **Assembly:** NASM (direncanakan)
- **Bootloader:** Limine
- **Compiler:** GCC / G++
- **Build System:** GNU Make
- **Virtualization:** QEMU
- **ISO Creation:** Xorriso
- **Target Virtual Machine:** Oracle VirtualBox

## Project Structure

```text
link-os/
├── boot/            # limine.conf, linker.ld
├── include/link/    # header kernel
├── kernel/
│   ├── core/        # kernel.cpp
│   ├── drivers/     # terminal, keyboard, font
│   ├── lib/         # memcpy, memset, dll.
│   └── shell/       # shell.cpp
├── tools/limine/
├── Makefile
├── prd.md
└── README.md
```

### Directory Description

| Directory | Responsibility |
|---|---|
| `boot/` | Bootloader configuration and kernel linker script |
| `include/` | Header files used by the kernel |
| `kernel/core/` | Main kernel implementation |
| `kernel/lib/` | Basic memory functions |
| `kernel/arch/` | Architecture-specific implementation |
| `kernel/drivers/` | Hardware drivers |
| `kernel/memory/` | Memory management |
| `kernel/process/` | Process management and scheduling |
| `kernel/shell/` | Terminal and shell implementation |
| `kernel/sync/` | Synchronization mechanisms |
| `kernel/fs/` | Filesystem implementation |
| `tools/limine/` | Limine bootloader utilities |
| `user/programs/` | Future user-space programs |
| `scripts/` | Development and build scripts |

---

## Requirements

LINK OS is currently developed and tested on Ubuntu Linux.

Install the required dependencies:

```bash
sudo apt update

sudo apt install -y \
    build-essential \
    gcc \
    g++ \
    make \
    nasm \
    qemu-system-x86 \
    xorriso \
    git
```

Check the installed tools:

```bash
g++ --version
nasm --version
make --version
qemu-system-x86_64 --version
xorriso --version
```

## Getting Started

### 1. Clone Repository

```bash
git clone https://github.com/Daffalbar/link-os.git

cd link-os
```

### 2. Prepare Limine

LINK OS uses Limine as its bootloader.

The project expects the Limine binary files and utility to be available inside:

```text
tools/limine/
```

If the directory does not contain the required Limine files, download the compatible Limine binary package and extract it into that directory.

Build the Limine utility:

```bash
cd tools/limine
make
cd ../..
```

Make sure the following files are available:

```text
tools/limine/
├── limine
├── limine-bios.sys
├── limine-bios-cd.bin
├── limine-uefi-cd.bin
└── BOOTX64.EFI
```

### 3. Build LINK OS

From the project root:

```bash
make clean
make
```

The build process will:

1. Compile the kernel source code.
2. Link the kernel into an ELF executable.
3. Prepare the ISO directory.
4. Copy the Limine bootloader files.
5. Generate a bootable ISO image.
6. Install the Limine BIOS stages.

If the build succeeds, the output should be available at:

```text
build/link-os.elf
build/link-os.iso
```

### 4. Run with QEMU

Run:

```bash
make run
```

QEMU will start a virtual machine and boot LINK OS from the generated ISO.

**Expected result at the current development stage:**

The virtual machine displays the LINK OS banner and a `link@localhost:~$` prompt.

| Command | Function |
|---|---|
| `help` | List available commands |
| `clear` | Clear the screen |
| `echo <text>` | Print text |

Press `Ctrl + C` in the terminal to stop QEMU.

---

## Development Workflow

Whenever you modify the kernel source code, rebuild the project:

```bash
make
```

Then run it again:

```bash
make run
```

To remove previous build artifacts:

```bash
make clean
```

Recommended Git workflow:

```bash
git checkout main
git pull origin main
git checkout -b feat/your-feature

# Make your changes, then test
make clean && make run

git add .
git commit -m "feat: describe your changes"
git push -u origin feat/your-feature
# Open a pull request to main
```

Avoid committing generated build files unless the team explicitly decides otherwise.

---

## Planned Features

The following features are planned for future development.

### 1. Kernel Foundation
- Kernel initialization
- Global Descriptor Table (GDT)
- Interrupt Descriptor Table (IDT)
- Interrupt handling
- Programmable Interval Timer (PIT)

### 2. Terminal and Input
- Framebuffer text renderer
- Keyboard driver
- Character input handling
- Command-line interface
- Basic shell commands

### 3. Memory Management
- Physical memory management
- Kernel heap allocator
- Memory allocation and deallocation

### 4. Process Management
- Process Control Block (PCB)
- Process identification (PID)
- Context switching
- Round Robin CPU scheduling

### 5. Synchronization
- Semaphore implementation
- Process blocking and waking
- Basic concurrency demonstration

### 6. Filesystem
- RAM-based filesystem
- File creation and deletion
- File reading and writing
- Directory management

---

## Development Notes

- LINK OS is a **monolithic kernel** project.
- The kernel is designed for x86_64.
- The project uses a freestanding C++ environment.
- Standard C++ runtime facilities are not assumed to be available.
- Hardware interaction and kernel functionality must be implemented directly.
- Features should represent actual kernel functionality, not merely simulated output.
- QEMU is the current development and testing environment.
- Keyboard input currently uses PS/2 polling; it will move to IRQ1 once the IDT is ready.
- The terminal font is `font8x8` by Daniel Hepper (public domain).

See [prd.md](prd.md) for scope, module contracts, and task distribution.

## Team

Developed by a team of Informatics students as part of an Operating Systems academic project.

**Repository:** [Daffalbar/link-os](https://github.com/Daffalbar/link-os)

---

*LINK OS — Learning how operating systems work, one layer at a time.*