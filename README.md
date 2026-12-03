# 1979 Bell Labs Research Unix V7 on macOS (DEC PDP-11/70 via SIMH)

A complete, reproducible setup for running **1979 Bell Labs Research Unix 7th Edition (V7)** on a simulated **16-bit DEC PDP-11/70** on macOS using **SIMH**—including **Bill Joy's original 1979 2BSD `vi` editor**, **Dennis Ritchie's original `cc` C compiler**, and custom **K&R Pre-ANSI C** system tools (`fastfetch`, `sysinfo`, 3D raymarched ASCII torus, and terminal Snake).

![Unix V7 boot screen](assets/unix-v7-boot.png)

> **Important:** You need your own copy of the original Unix distribution archives before using this setup. Download [Research Unix V7 (`v7.tar.gz`)](https://www.tuhs.org/Archive/Distributions/Research/Keith_Bostic_v7/v7.tar.gz) and [2BSD (`spencer_2bsd.tar.gz`)](https://www.tuhs.org/Archive/Distributions/UCB/2BSD/spencer_2bsd.tar.gz) from the TUHS archive.

---

## 1. Sources & Emulated Hardware

* **Original OS Tape:** Bell Labs Research Unix 7th Edition (`Keith_Bostic_v7/v7.tar.gz` via The Unix Heritage Society / TUHS Archive)
* **2BSD Add-ons (`vi`, `ex`, `csh`, `termcap`):** UC Berkeley 2BSD (`2BSD/spencer_2bsd.tar.gz` via TUHS Archive)
* **Simulator:** SIMH `pdp11` V3.12-3 on macOS
* **Emulated Hardware:**
  * **CPU:** DEC PDP-11/70 (`16-bit` word, `16-bit` pointers, Split Instruction/Data address space)
  * **Memory:** `2,048 KB` (`2 MB`) physical RAM; `128 KB` (`2,048` 64-byte MMU clicks) max per user process
  * **Disk:** DEC RP06 (`rp06.dsk`, `~176 MB`)
  * **Tape Drives:** TU16 (`tu0` -> `/dev/rmt0`) & TM11 (`tm0` -> `/dev/vmt0`)

---

## 2. Host Preparation (macOS)

### Install SIMH & Fetch the 1979 TUHS Archives
```sh
brew install simh
mkdir -p ~/unix-v7 && cd ~/unix-v7

# 1. Bell Labs Research Unix V7 (1979)
curl -fL "https://www.tuhs.org/Archive/Distributions/Research/Keith_Bostic_v7/v7.tar.gz" -o v7.tar.gz
tar -xzf v7.tar.gz

# 2. UC Berkeley 2BSD (1979 - Bill Joy's vi, ex, csh, termcap)
curl -fL "https://www.tuhs.org/Archive/Distributions/UCB/2BSD/spencer_2bsd.tar.gz" -o 2bsd.tar.gz
mkdir -p 2bsd && tar -xzf 2bsd.tar.gz -C 2bsd
```

### Build `usr.tap` and `vi.tap` for SIMH
`v7.tap` contains 7 tape files separated by tape marks (boot blocks, `mkfs`, `restor`, root dump, and `/usr` dump). Run `python3 scripts/build_tapes.py` to:
1. Extract Tape File 6 (`/usr`) from `v7.tap` into `usr.tap`.
2. Package `2bsd/bin` and `2bsd/src/ex` into a V7-compatible SIMH tape (`vi.tap`).

---

## 3. Installing Research Unix V7 From Scratch

### Step 1: Launch SIMH
```sh
pdp11 boot.ini
```

### Step 2: Format & Restore the Root Partition (`hp(0,0)`)
At the `Boot :` prompt:
1. **Format root (`mkfs`):**
   * Type: `ht(0,3)`
   * `file sys size:` `5000`
   * `file system:` `hp(0,0)`
2. **Restore root filesystem (`restor`):**
   * Type: `ht(0,4)`
   * `Tape?` `ht(0,5)`
   * `Disk?` `hp(0,0)`
   * Press **Enter** at `Last chance before scribbling on disk.`

### Step 3: Boot Single-User Mode (`#`) & Format `/usr` (`/dev/rrp3`)
1. At `Boot :`, boot the kernel with RP06 + TU16 + TM11 drivers enabled:
   ```text
   hp(0,0)hptmunix
   ```
2. Create device nodes in `/dev` and format `/dev/rrp3` (`145,673` blocks):
   ```sh
   cd /dev && make rp06 ht tm && cd /
   /etc/mkfs /dev/rrp3 145673
   ```

### Step 4: Restore `/usr` From `usr.tap`
1. Press **`Ctrl-E`** to pause SIMH (`sim>`), swap `usr.tap` onto `tu0`, and resume:
   ```text
   att tu0 usr.tap
   cont
   ```
2. Press **Enter** to return to `#`, restore `/usr` *(press **Enter** at `Last chance...`)*, and sync:
   ```sh
   restor rf /dev/rmt0 /dev/rrp3
   sync
   ```
3. Re-attach `v7.tap` to `tu0` and reboot into multi-user mode:
   * Press **`Ctrl-E`** -> `att tu0 v7.tap` -> `boot tu0`
   * At `Boot :`, type `hp(0,0)hptmunix`
   * At `#`, press **`Ctrl-D`** to enter multi-user mode (automatically mounts `/dev/rp3` on `/usr`).
   * Log in as **`root`** with password **`root`**.

---

## 4. Installing Bill Joy's 1979 `vi` & Fixing Terminal Quirks

### Extract & Install 2BSD `vi`, `ex`, `csh`, and `termcap`
```sh
/etc/mknod /dev/vmt0 c 12 0
mkdir /usr/2bsd && cd /usr/2bsd && tar xvf /dev/vmt0
cp bin/ucb/ex bin/ucb/clear bin/ucb/head bin/ucb/strings bin/csh /bin
ln /bin/ex /bin/vi
cp bin/lib/ex* /usr/lib
cp bin/etc/termcap /etc/termcap
```

### Configure VT100 Terminal & Modern Erase/Kill/Interrupt Keys
In 1979 Unix V7:
* `#` is the default backspace (`erase`) character.
* `@` is the default line-kill (`kill`) character.
* `Delete` (`0177`) is `SIGINT` (instead of `Ctrl-C`).

Add a native ANSI/VT100 entry to `/etc/termcap` and persist modern `stty` settings in `/.profile`:
```sh
echo 'd0|vt100|dec vt100:co#80:li#24:cl=\E[H\E[2J:cm=\E[%i%d;%dH:ce=\E[K:cd=\E[J:up=\E[A:do=\E[B:nd=\E[C:bc=\E[D:ho=\E[H:ku=\EOA:kd=\EOB:kr=\EOC:kl=\EOD:' >> /etc/termcap

cat > /.profile << 'EOF'
TERM=vt100; export TERM
stty erase '^H' kill '^U' intr '^C'
EOF
```

---

## 5. Daily Boot & Safe Shutdown

### Booting
```sh
cd ~/unix-v7 && pdp11 boot.ini
# At Boot :  -> hp(0,0)hptmunix
# At #       -> Ctrl-D -> login: root / password: root
```

### Safe Shutdown (Always Run Before Closing Terminal)
```sh
sync
sync
# Press Ctrl-E to reach sim>
sim> quit
```

---

## 6. 1979 K&R C Notes (PDP-11/70)
* **Pre-ANSI Function Syntax:** Parameter types are declared after the parameter list (`int rnd(m) int m; { ... }`). Keywords like `void`, `const`, `signed`, `long long`, and format specifiers like `%zu` do not exist.
* **Data Type Sizes:** `char` = `1` byte, `short`/`int`/`unsigned`/all pointers = `2` bytes (`16-bit`), `long`/`float`/`time_t`/`off_t` = `4` bytes (`32-bit`), `double` = `8` bytes, `struct stat` = `30` bytes.

---

## Upstream Archives & Source Links

- [Research Unix V7 Tape](https://www.tuhs.org/Archive/Distributions/Research/Keith_Bostic_v7/v7.tar.gz)
- [2BSD Distribution](https://www.tuhs.org/Archive/Distributions/UCB/2BSD/spencer_2bsd.tar.gz)
- [Browsable 1979 Unix V7 Source Tree](https://minnie.tuhs.org/cgi-bin/utree.pl?file=V7)
- [Open SIMH PDP-11 Simulator](https://github.com/open-simh/simh)
