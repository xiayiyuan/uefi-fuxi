// SPDX-License-Identifier: BSD-3-Clause
// Reservations: socrates uefiplat.cfg (OS3.0.304.0.WMKCNXM).
// UEFI allocations remain experimental QRD8550 layout candidates. See PORTING.md.
#include <Library/MemoryMapLib.h>
#include <Library/BaseLib.h>
#include <Library/BaseMemoryLib.h>
#include <Library/FdtLib.h>
#include "SocratesMemoryMap.h"

STATIC EFI_MEMORY_REGION_DESCRIPTOR gMemoryDescriptor[] = {
  // Generated from evidence/uefiplat.cfg, extracted from the socrates factory
  // package (OS3.0.304.0.WMKCNXM, xbl_config). Do not hand-edit.
  {"NOMAP", 0x80000000, 0x01200000, HobOnlyNoCacheSetting, MEM_RES, UNCACHEABLE, Reserv, UNCACHED_UNBUFFERED_XN},
  {"RSRV0", 0x81200000, 0x00800000, AddMem, SYS_MEM, SYS_MEM_CAP, Reserv, WRITE_BACK_XN},
  {"XBL DT", 0x81A00000, 0x00040000, AddMem, SYS_MEM, SYS_MEM_CAP, Reserv, WRITE_BACK_XN},
  {"XBL Ramdump", 0x81A40000, 0x001C0000, AddMem, MEM_RES, UNCACHEABLE, Reserv, UNCACHED_UNBUFFERED_XN},
  {"AOP", 0x81C00000, 0x000A0000, AddMem, MEM_RES, UNCACHEABLE, Reserv, UNCACHED_UNBUFFERED_XN},
  {"SMEM", 0x81D00000, 0x00200000, AddMem, MEM_RES, UNCACHEABLE, Reserv, UNCACHED_UNBUFFERED_XN},
  {"RSRV1", 0x86E00000, 0x02A00000, AddMem, MEM_RES, SYS_MEM_CAP, Reserv, WRITE_BACK_XN},
  {"PIL Reserved", 0x89800000, 0x19280000, AddMem, MEM_RES, UNCACHEABLE, Reserv, UNCACHED_UNBUFFERED_XN},
  {"Display Demura", 0xA2A80000, 0x02B00000, AddMem, MEM_RES, SYS_MEM_CAP, Reserv, WRITE_THROUGH_XN},
  {"RSRV2", 0xA5580000, 0x00B80000, AddMem, MEM_RES, SYS_MEM_CAP, Reserv, WRITE_BACK_XN},
  {"DBI Dump", 0xA6100000, 0x00F00000, NoHob, MMAP_IO, INITIALIZED, Conv, UNCACHED_UNBUFFERED_XN},
  {"UEFI FD", 0xA7000000, 0x00400000, AddMem, SYS_MEM, SYS_MEM_CAP, BsData, WRITE_BACK},
  {"UEFI FD Reserved", 0xA7400000, 0x00200000, AddMem, SYS_MEM, SYS_MEM_CAP, BsData, WRITE_BACK},
  {"CPU Vectors", 0xA7600000, 0x00001000, AddMem, SYS_MEM, SYS_MEM_CAP, BsData, WRITE_BACK},
  {"Info Blk", 0xA7601000, 0x00001000, AddMem, SYS_MEM, SYS_MEM_CAP, RtData, WRITE_BACK_XN},
  {"MMU PageTables", 0xA7602000, 0x00003000, AddMem, SYS_MEM, SYS_MEM_CAP, BsData, WRITE_BACK_XN},
  {"Log Buffer", 0xA7605000, 0x00008000, AddMem, SYS_MEM, SYS_MEM_CAP, RtData, WRITE_BACK_XN},
  {"UEFI Stack", 0xA760D000, 0x00040000, AddMem, SYS_MEM, SYS_MEM_CAP, BsData, WRITE_BACK_XN},
  {"SEC Heap", 0xA764D000, 0x0008C000, AddMem, SYS_MEM, SYS_MEM_CAP, BsData, WRITE_BACK_XN},
  {"Sched Heap", 0xA76D9000, 0x00400000, AddMem, SYS_MEM, SYS_MEM_CAP, BsData, WRITE_BACK_XN},
  {"FV Region", 0xA7AD9000, 0x00400000, AddMem, SYS_MEM, SYS_MEM_CAP, BsData, WRITE_BACK_XN},
  {"UEFI RESV", 0xA7ED9000, 0x00127000, AddMem, SYS_MEM, SYS_MEM_CAP, BsData, WRITE_BACK_XN},
  {"Kernel", 0xA8000000, 0x10000000, AddMem, SYS_MEM, SYS_MEM_CAP, Reserv, WRITE_BACK_XN},
  {"Display Reserved", 0xB8000000, 0x02B00000, AddMem, MEM_RES, SYS_MEM_CAP, Reserv, WRITE_THROUGH_XN},
  {"DXE Heap", 0xBAB00000, 0x0D1C0000, AddMem, SYS_MEM, SYS_MEM_CAP, Conv, WRITE_BACK_XN},
  {"TZApps Reserved", 0xD8800000, 0x08A00000, AddMem, MEM_RES, UNCACHEABLE, Reserv, UNCACHED_UNBUFFERED_XN},
  {"RSRV3", 0xEEB00000, 0x04B00000, AddMem, MEM_RES, SYS_MEM_CAP, Reserv, WRITE_BACK_XN},
  {"NOMAP", 0xFF800000, 0x00800000, HobOnlyNoCacheSetting, MEM_RES, UNCACHEABLE, Reserv, UNCACHED_UNBUFFERED_XN},
  {"IMEM Base", 0x14680000, 0x0002A000, NoHob, MMAP_IO, INITIALIZED, Conv, NS_DEVICE},
  {"IMEM Cookie Base", 0x146AA000, 0x00016000, AddDev, MMAP_IO, INITIALIZED, Conv, NS_DEVICE},
  {"IPC_ROUTER_TOP", 0x00400000, 0x00100000, AddDev, MMAP_IO, UNCACHEABLE, MmIO, NS_DEVICE},
  {"SECURITY CONTROL", 0x00780000, 0x00007000, AddDev, MMAP_IO, UNCACHEABLE, MmIO, NS_DEVICE},
  {"QUP", 0x00800000, 0x00300000, AddDev, MMAP_IO, UNCACHEABLE, MmIO, NS_DEVICE},
};

#define SOCRATES_RANGE_LIMIT MAX_ARM_MEMORY_REGION_DESCRIPTOR_COUNT
#define SOCRATES_PAGE_MASK 0xfffULL

typedef struct { UINT64 Base; UINT64 End; } SOCRATES_RAM_RANGE;
STATIC EFI_MEMORY_REGION_DESCRIPTOR mPrepared[SOCRATES_RANGE_LIMIT];
STATIC UINTN mPreparedCount;

STATIC BOOLEAN
SocratesEnabled (CONST VOID *Fdt, INT32 Node)
{
  INT32 Length;
  CONST CHAR8 *Status = FdtGetProp (Fdt, Node, "status", &Length);
  return Status == NULL ||
    (Length == 3 && CompareMem (Status, "ok", 3) == 0) ||
    (Length == 5 && CompareMem (Status, "okay", 5) == 0);
}

STATIC BOOLEAN
SocratesRanges (CONST VOID *Fdt, INT32 Node, SOCRATES_RAM_RANGE *Ranges, UINTN *Count)
{
  INT32 Length;
  CONST UINT8 *Reg = FdtGetProp (Fdt, Node, "reg", &Length);
  if (Reg == NULL) { return TRUE; }
  if (Length < 0 || (Length % 16) != 0) { return FALSE; }
  for (INT32 At = 0; At < Length; At += 16) {
    UINT64 Base = Fdt64ToCpu (ReadUnaligned64 (Reg + At));
    UINT64 Size = Fdt64ToCpu (ReadUnaligned64 (Reg + At + 8));
    if (Size == 0) { continue; }
    if (Size > MAX_UINT64 - Base || *Count == SOCRATES_RANGE_LIMIT) { return FALSE; }
    Ranges[(*Count)++] = (SOCRATES_RAM_RANGE){Base, Base + Size};
  }
  return TRUE;
}

STATIC BOOLEAN
SocratesTwoCells (CONST VOID *Fdt, INT32 Node, CONST CHAR8 *Name)
{
  INT32 Length;
  CONST VOID *Value = FdtGetProp (Fdt, Node, Name, &Length);
  return Value != NULL && Length == 4 && Fdt32ToCpu (ReadUnaligned32 (Value)) == 2;
}

STATIC BOOLEAN
SocratesCut (SOCRATES_RAM_RANGE *Ranges, UINTN *Count, SOCRATES_RAM_RANGE Cut)
{
  SOCRATES_RAM_RANGE Out[SOCRATES_RANGE_LIMIT];
  UINTN Used = 0;
  for (UINTN I = 0; I < *Count; I++) {
    SOCRATES_RAM_RANGE R = Ranges[I];
    if (R.End <= Cut.Base || R.Base >= Cut.End) {
      if (Used == SOCRATES_RANGE_LIMIT) { return FALSE; }
      Out[Used++] = R;
    } else {
      if (R.Base < Cut.Base) {
        if (Used == SOCRATES_RANGE_LIMIT) { return FALSE; }
        Out[Used++] = (SOCRATES_RAM_RANGE){R.Base, Cut.Base};
      }
      if (R.End > Cut.End) {
        if (Used == SOCRATES_RANGE_LIMIT) { return FALSE; }
        Out[Used++] = (SOCRATES_RAM_RANGE){Cut.End, R.End};
      }
    }
  }
  CopyMem (Ranges, Out, Used * sizeof (*Out));
  *Count = Used;
  return TRUE;
}

STATIC BOOLEAN
SocratesAppend (EFI_MEMORY_REGION_DESCRIPTOR Descriptor, UINT64 Base, UINT64 End, UINTN *Count)
{
  if (End <= Base) { return TRUE; }
  if ((Base | End) & SOCRATES_PAGE_MASK) { return FALSE; }
  if (*Count >= SOCRATES_RANGE_LIMIT - 1) { return FALSE; }
  Descriptor.Address = Base;
  Descriptor.Length = End - Base;
  mPrepared[(*Count)++] = Descriptor;
  return TRUE;
}

STATIC EFI_MEMORY_REGION_DESCRIPTOR
SocratesFreeDescriptor (VOID)
{
  EFI_MEMORY_REGION_DESCRIPTOR Result = {
    "FDT RAM", 0, 0, AddMem, SYS_MEM, SYS_MEM_CAP, Conv, WRITE_BACK_XN
  };
  return Result;
}

STATIC BOOLEAN
SocratesInitrd (CONST VOID *Fdt, SOCRATES_RAM_RANGE *Range)
{
  INT32 Chosen = FdtPathOffset (Fdt, "/chosen");
  INT32 StartLength, EndLength;
  if (Chosen < 0) { return FALSE; }
  CONST VOID *Start = FdtGetProp (Fdt, Chosen, "linux,initrd-start", &StartLength);
  CONST VOID *End = FdtGetProp (Fdt, Chosen, "linux,initrd-end", &EndLength);
  if (Start == NULL || End == NULL || (StartLength != 4 && StartLength != 8) ||
      (EndLength != 4 && EndLength != 8)) { return FALSE; }
  Range->Base = StartLength == 4 ? Fdt32ToCpu (ReadUnaligned32 (Start)) :
    Fdt64ToCpu (ReadUnaligned64 (Start));
  Range->End = EndLength == 4 ? Fdt32ToCpu (ReadUnaligned32 (End)) :
    Fdt64ToCpu (ReadUnaligned64 (End));
  return Range->Base < Range->End && Range->End <= MAX_UINT64 - SOCRATES_PAGE_MASK;
}


VOID
SocratesPrepareMemoryMap (IN CONST VOID *Fdt)
{
  SOCRATES_RAM_RANGE Free[SOCRATES_RANGE_LIMIT];
  SOCRATES_RAM_RANGE Reserved[SOCRATES_RANGE_LIMIT];
  SOCRATES_RAM_RANGE Inputs[2];
  UINTN FreeCount = 0, ReservedCount = 0, Count = 0;
  INT32 Root, Memory, Res, Length, Mpss;
  CONST VOID *Value;
  BOOLEAN MpssDisabled;

  mPreparedCount = 0;
  if (Fdt == NULL || ((UINTN)Fdt & 3) || FdtCheckHeader (Fdt) != 0) { return; }
  Root = FdtPathOffset (Fdt, "/");
  Memory = FdtPathOffset (Fdt, "/memory");
  Res = FdtPathOffset (Fdt, "/reserved-memory");
  // These corrections are qualified against the 8 GiB socrates layout only.
  if (Root < 0 || Memory < 0 || Res < 0 ||
      !SocratesTwoCells (Fdt, Root, "#address-cells") || !SocratesTwoCells (Fdt, Root, "#size-cells") ||
      !SocratesTwoCells (Fdt, Res, "#address-cells") || !SocratesTwoCells (Fdt, Res, "#size-cells")) { return; }
  Value = FdtGetProp (Fdt, Memory, "ddr_size", &Length);
  if (Value == NULL || Length != 4 || Fdt32ToCpu (ReadUnaligned32 (Value)) != 8 ||
      !SocratesEnabled (Fdt, Memory) || !SocratesRanges (Fdt, Memory, Free, &FreeCount) ||
      FreeCount == 0 || !SocratesInitrd (Fdt, &Inputs[0])) { return; }
  BOOLEAN HasHighBank = FALSE;
  for (UINTN I = 0; I < FreeCount; I++) {
    UINT64 Base = Free[I].Base;
    UINT64 End = Free[I].End;
    if (!((Base >= 0x80000000ULL && End <= 0x100000000ULL) ||
          (Base >= 0x880000000ULL && End <= 0xa00000000ULL))) { return; }
    if (Base == 0x8c0000000ULL && End == 0xa00000000ULL) { HasHighBank = TRUE; }
    for (UINTN J = 0; J < I; J++) {
      if (Base < Free[J].End && End > Free[J].Base) { return; }
    }
  }
  if (!HasHighBank) { return; }
  for (INT32 Node = FdtFirstSubnode (Fdt, Res); Node >= 0; Node = FdtNextSubnode (Fdt, Node)) {
    if (SocratesEnabled (Fdt, Node) && !SocratesRanges (Fdt, Node, Reserved, &ReservedCount)) { return; }
  }
  // Preserve the FDT reservation block, including entries outside /reserved-memory.
  UINT32 Total = FdtTotalSize (Fdt);
  UINT32 Offset = Fdt32ToCpu (ReadUnaligned32 ((CONST UINT8 *)Fdt + 16));
  BOOLEAN Terminated = FALSE;
  if (Total < 40 || Total > SIZE_4MB || Offset < 40 || (Offset & 7)) { return; }
  while (Offset <= Total && Total - Offset >= 16) {
    UINT64 Base = Fdt64ToCpu (ReadUnaligned64 ((CONST UINT8 *)Fdt + Offset));
    UINT64 Size = Fdt64ToCpu (ReadUnaligned64 ((CONST UINT8 *)Fdt + Offset + 8));
    Offset += 16;
    if (Base == 0 && Size == 0) { Terminated = TRUE; break; }
    if (Size > MAX_UINT64 - Base || ReservedCount == SOCRATES_RANGE_LIMIT) { return; }
    Reserved[ReservedCount++] = (SOCRATES_RAM_RANGE){Base, Base + Size};
  }
  if (!Terminated) { return; }
  for (UINTN I = 0; I < ReservedCount; I++) {
    if (!SocratesCut (Free, &FreeCount, Reserved[I])) { return; }
  }
  // Keep the ADSP's fixed DMA buffer and both ABL handoff inputs out of DXE allocations.
  if (!SocratesCut (Free, &FreeCount, (SOCRATES_RAM_RANGE){0xd0000000, 0xd0010000}) ||
      (UINT64)(UINTN)Fdt > MAX_UINT64 - Total - SOCRATES_PAGE_MASK) { return; }
  Inputs[1] = (SOCRATES_RAM_RANGE){(UINT64)(UINTN)Fdt, (UINT64)(UINTN)Fdt + Total};
  for (UINTN I = 0; I < ARRAY_SIZE (Inputs); I++) {
    if (!((Inputs[I].Base >= 0x80000000ULL && Inputs[I].End <= 0x100000000ULL) ||
          (Inputs[I].Base >= 0x880000000ULL && Inputs[I].End <= 0xa00000000ULL))) { return; }
    Inputs[I].Base &= ~SOCRATES_PAGE_MASK;
    Inputs[I].End = (Inputs[I].End + SOCRATES_PAGE_MASK) & ~SOCRATES_PAGE_MASK;
    if (!SocratesCut (Free, &FreeCount, Inputs[I])) { return; }
  }
  Mpss = FdtPathOffset (Fdt, "/reserved-memory/mpss_region@89800000");
  Value = Mpss < 0 ? NULL : FdtGetProp (Fdt, Mpss, "status", &Length);
  MpssDisabled = Value != NULL && Length == 9 && CompareMem (Value, "disabled", 9) == 0;

  for (UINTN I = 0; I < ARRAY_SIZE (gMemoryDescriptor); I++) {
    EFI_MEMORY_REGION_DESCRIPTOR D = gMemoryDescriptor[I];
    BOOLEAN Reclaim = AsciiStrCmp (D.Name, "NOMAP 811D0000") == 0 ||
      AsciiStrCmp (D.Name, "RSRV0 gap0") == 0 ||
      (D.Address == 0x81a40000 && AsciiStrCmp (D.Name, "XBL Ramdump") == 0) ||
      AsciiStrCmp (D.Name, "RSRV1") == 0 || AsciiStrCmp (D.Name, "PIL Reserved gap1") == 0 ||
      AsciiStrCmp (D.Name, "NOMAP FFE00000") == 0 ||
      (MpssDisabled && AsciiStrCmp (D.Name, "PIL Reserved gap0") == 0);
    // Existing free memory is also bounded by the live bank table. In particular,
    // the stale 0xe671d000 run must not include the inaccessible firmware gap.
    BOOLEAN ExistingFree = D.MemoryType == Conv && D.ResourceType == SYS_MEM;
    if (!Reclaim && !ExistingFree) {
      if (!SocratesAppend (D, D.Address, D.Address + D.Length, &Count)) { return; }
      continue;
    }
    SOCRATES_RAM_RANGE Keep[SOCRATES_RANGE_LIMIT] = {{D.Address, D.Address + D.Length}};
    UINTN KeepCount = 1;
    for (UINTN J = 0; J < FreeCount; J++) {
      UINT64 Base = MAX (D.Address, Free[J].Base);
      UINT64 End = MIN (D.Address + D.Length, Free[J].End);
      Base = (Base + 0xfff) & ~0xfffULL;
      End &= ~0xfffULL;
      if (Base >= End) { continue; }
      EFI_MEMORY_REGION_DESCRIPTOR Available = ExistingFree ? D : SocratesFreeDescriptor ();
      if (!SocratesAppend (Available, Base, End, &Count) ||
          !SocratesCut (Keep, &KeepCount, (SOCRATES_RAM_RANGE){Base, End})) { return; }
    }
    // Unproven parts stay reserved, including active firmware and peripheral ranges.
    for (UINTN J = 0; J < KeepCount; J++) {
      EFI_MEMORY_REGION_DESCRIPTOR Held = D;
      if (ExistingFree) {
        Held.ResourceType = MEM_RES;
        Held.MemoryType = Reserv;
        Held.HobOption = HobOnlyNoCacheSetting;
        // Boot inputs are explicitly mapped below.
        for (UINTN K = 0; K < ARRAY_SIZE (Inputs); K++) {
          if (Inputs[K].Base < Keep[J].End && Inputs[K].End > Keep[J].Base) {
            Held.HobOption = AddMem;
            break;
          }
        }
      }
      if (!SocratesAppend (Held, Keep[J].Base, Keep[J].End, &Count)) { return; }
    }
  }
  // Map handoff inputs that lie in gaps in the original firmware map.
  for (UINTN I = 0; I < ARRAY_SIZE (Inputs); I++) {
    SOCRATES_RAM_RANGE Missing[SOCRATES_RANGE_LIMIT] = {Inputs[I]};
    UINTN MissingCount = 1;
    for (UINTN J = 0; J < Count; J++) {
      if (!SocratesCut (Missing, &MissingCount, (SOCRATES_RAM_RANGE){mPrepared[J].Address,
          mPrepared[J].Address + mPrepared[J].Length})) { return; }
    }
    EFI_MEMORY_REGION_DESCRIPTOR Held = {
      "ABL input", 0, 0, AddMem, MEM_RES, SYS_MEM_CAP, Reserv, WRITE_BACK_XN
    };
    for (UINTN J = 0; J < MissingCount; J++) {
      if (!SocratesAppend (Held, Missing[J].Base, Missing[J].End, &Count)) { return; }
    }
  }
  // Add bank fragments omitted by the static map, including the 30 MiB high run.
  for (UINTN I = 0; I < Count; I++) {
    if (!SocratesCut (Free, &FreeCount, (SOCRATES_RAM_RANGE){mPrepared[I].Address,
        mPrepared[I].Address + mPrepared[I].Length})) { return; }
  }
  for (UINTN I = 0; I < FreeCount; I++) {
    UINT64 Base = (Free[I].Base + 0xfff) & ~0xfffULL;
    UINT64 End = Free[I].End & ~0xfffULL;
    if (!SocratesAppend (SocratesFreeDescriptor (), Base, End, &Count)) { return; }
  }
  mPreparedCount = Count;
}

VOID
GetMemoryMap (
  OUT EFI_MEMORY_REGION_DESCRIPTOR **MemoryDescriptor,
  OUT UINT8                         *MemoryDescriptorCount)
{
  // Pass Data
  *MemoryDescriptor      = mPreparedCount ? mPrepared : gMemoryDescriptor;
  *MemoryDescriptorCount = mPreparedCount ? (UINT8)mPreparedCount : ARRAY_SIZE (gMemoryDescriptor);
}
