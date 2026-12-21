// SPDX-License-Identifier: BSD-2-Clause-Patent
// Publish the FAT payload volume appended after the UEFI FD in RAM.
//
// Port of fuxiPkg/Drivers/FuxiPayloadRamDiskDxe. socrates boots a kernel image
// whose layout is [boot shim][UEFI FD][FAT payload] (socrates.toml in_place),
// so the volume sits at PcdFdBaseAddress + PcdFdSize. The shim header shifts it
// by a few hundred bytes, therefore the first sectors are scanned instead of
// trusting an exact address.

#include <Uefi.h>
#include <Library/BaseLib.h>
#include <Library/BaseMemoryLib.h>
#include <Library/DebugLib.h>
#include <Library/PcdLib.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Protocol/BlockIo.h>
#include <Protocol/GraphicsOutput.h>
#include <Protocol/DevicePath.h>

#define SOCRATES_RAM_BLOCK_SIZE   512
#define SOCRATES_SCAN_BACK        0x2000ULL
#define SOCRATES_SCAN_STEP        4
#define SOCRATES_SCAN_LIMIT       0x10000000ULL
// The payload volume is the full FAT partition (192 MiB for socrates), so the
// plausibility bound must be far above the scan window, not a multiple of it.
#define SOCRATES_MAX_PAYLOAD      (2ULL * 1024 * 1024 * 1024)
#define SOCRATES_DIAG_STALL_US    5000000ULL

#pragma pack(1)
typedef struct {
  VENDOR_DEVICE_PATH          Vendor;
  EFI_DEVICE_PATH_PROTOCOL    End;
} SOCRATES_PAYLOAD_DEVICE_PATH;
#pragma pack()

STATIC SOCRATES_PAYLOAD_DEVICE_PATH  mDevicePath = {
  {
    { HARDWARE_DEVICE_PATH, HW_VENDOR_DP, { (UINT8)sizeof (VENDOR_DEVICE_PATH), (UINT8)(sizeof (VENDOR_DEVICE_PATH) >> 8) } },
    { 0x5C4E9A21, 0x8B3D, 0x4F62, { 0x9E, 0x17, 0x2D, 0x5A, 0x6C, 0x8B, 0x4F, 0x03 } }
  },
  { END_DEVICE_PATH_TYPE, END_ENTIRE_DEVICE_PATH_SUBTYPE, { sizeof (EFI_DEVICE_PATH_PROTOCOL), 0 } }
};

STATIC UINT8               *mPayloadBase;
STATIC EFI_SYSTEM_TABLE    *mSystemTable;

STATIC
VOID
DiagPrint (
  IN CONST CHAR16  *Text
  )
{
  if ((mSystemTable != NULL) && (mSystemTable->ConOut != NULL)) {
    mSystemTable->ConOut->OutputString (mSystemTable->ConOut, (CHAR16 *)Text);
  }
}

STATIC
VOID
DiagPrintHex (
  IN CONST CHAR16  *Label,
  IN UINT64        Value
  )
{
  CHAR16  Buf[64];
  UINTN   Index;

  for (Index = 0; Label[Index] != 0; Index++) {
    Buf[Index] = Label[Index];
  }
  Buf[Index++] = L'0';
  Buf[Index++] = L'x';
  {
    UINTN  Shift;
    BOOLEAN  Started = FALSE;
    for (Shift = 60; ; Shift -= 4) {
      UINTN  Digit = (UINTN)((Value >> Shift) & 0xF);
      if ((Digit != 0) || Started || (Shift == 0)) {
        Started = TRUE;
        Buf[Index++] = (CHAR16)(Digit < 10 ? (L'0' + Digit) : (L'a' + Digit - 10));
      }
      if (Shift == 0) {
        break;
      }
    }
  }
  Buf[Index++] = L'\n';
  Buf[Index]   = 0;
  DiagPrint (Buf);
}
STATIC EFI_BLOCK_IO_MEDIA  mMedia;

STATIC
BOOLEAN
IsFat32BootSector (
  IN CONST UINT8  *Sector
  )
{
  if ((Sector[0] != 0xEB) && (Sector[0] != 0xE9)) {
    return FALSE;
  }
  if ((Sector[510] != 0x55) || (Sector[511] != 0xAA)) {
    return FALSE;
  }
  if (ReadUnaligned16 ((CONST UINT16 *)(Sector + 11)) != SOCRATES_RAM_BLOCK_SIZE) {
    return FALSE;
  }
  return (BOOLEAN)(CompareMem ((CONST VOID *)(Sector + 82), "FAT32   ", 8) == 0);
}

STATIC
EFI_STATUS
EFIAPI
PayloadReset (
  IN EFI_BLOCK_IO_PROTOCOL  *This,
  IN BOOLEAN                ExtendedVerification
  )
{
  return EFI_SUCCESS;
}

STATIC
EFI_STATUS
EFIAPI
PayloadRead (
  IN  EFI_BLOCK_IO_PROTOCOL  *This,
  IN  UINT32                 MediaId,
  IN  EFI_LBA                Lba,
  IN  UINTN                  BufferSize,
  OUT VOID                   *Buffer
  )
{
  if (Buffer == NULL) {
    return EFI_INVALID_PARAMETER;
  }
  if (MediaId != mMedia.MediaId) {
    return EFI_MEDIA_CHANGED;
  }
  if ((BufferSize % SOCRATES_RAM_BLOCK_SIZE) != 0) {
    return EFI_BAD_BUFFER_SIZE;
  }
  if ((Lba > mMedia.LastBlock) || ((BufferSize / SOCRATES_RAM_BLOCK_SIZE) > (mMedia.LastBlock + 1 - Lba))) {
    return EFI_INVALID_PARAMETER;
  }
  CopyMem (Buffer, mPayloadBase + (UINTN)Lba * SOCRATES_RAM_BLOCK_SIZE, BufferSize);
  return EFI_SUCCESS;
}

STATIC
EFI_STATUS
EFIAPI
PayloadWrite (
  IN EFI_BLOCK_IO_PROTOCOL  *This,
  IN UINT32                 MediaId,
  IN EFI_LBA                Lba,
  IN UINTN                  BufferSize,
  IN VOID                   *Buffer
  )
{
  return EFI_WRITE_PROTECTED;
}

STATIC
EFI_STATUS
EFIAPI
PayloadFlush (
  IN EFI_BLOCK_IO_PROTOCOL  *This
  )
{
  return EFI_SUCCESS;
}

STATIC EFI_BLOCK_IO_PROTOCOL  mBlockIo = {
  EFI_BLOCK_IO_PROTOCOL_REVISION,
  &mMedia,
  PayloadReset,
  PayloadRead,
  PayloadWrite,
  PayloadFlush
};

// ConOut is not wired to the socrates panel, so report progress straight into
// the framebuffer: yellow = driver entered, green = volume published,
// red = no FAT payload found in the scan window.
STATIC
VOID
PaintBar (
  IN UINT32  Rgb
  )
{
  EFI_GRAPHICS_OUTPUT_PROTOCOL  *Gop;
  UINT32                        Pixel;

  if (EFI_ERROR (gBS->LocateProtocol (&gEfiGraphicsOutputProtocolGuid, NULL, (VOID **)&Gop))) {
    return;
  }

  Pixel = Rgb;
  Gop->Blt (Gop, (EFI_GRAPHICS_OUTPUT_BLT_PIXEL *)&Pixel, EfiBltVideoFill, 0, 0, 0, 0, 320, 40, 0);
}

EFI_STATUS
EFIAPI
SocratesPayloadRamDiskDxeEntry (
  IN EFI_HANDLE        ImageHandle,
  IN EFI_SYSTEM_TABLE  *SystemTable
  )
{
  UINT64      FdBase;
  UINT64      FdSize;
  UINT64      First;
  UINT64      Offset;
  UINT8       *Candidate;
  UINT8       *Base;
  UINT16      BytesPerSector;
  UINT32      TotalSectors;
  UINT64      TotalBytes;
  EFI_HANDLE  Handle;
  EFI_STATUS  Status;

  mSystemTable = SystemTable;

  PaintBar (0x00FFFF00);

  FdBase = FixedPcdGet64 (PcdFdBaseAddress);
  FdSize = (UINT64)FixedPcdGet32 (PcdFdSize);
  First  = FdBase + FdSize;
  if (First > SOCRATES_SCAN_BACK) {
    First -= SOCRATES_SCAN_BACK;
  }

  DiagPrintHex (L"SOCPAY base ", FdBase);
  DiagPrintHex (L"SOCPAY size ", FdSize);

  Base = NULL;
  for (Offset = 0; Offset < SOCRATES_SCAN_LIMIT; Offset += SOCRATES_SCAN_STEP) {
    Candidate = (UINT8 *)(UINTN)(First + Offset);
    if (IsFat32BootSector (Candidate)) {
      Base = Candidate;
      break;
    }
  }

  if (Base == NULL) {
    PaintBar (0x00FF0000);
    DiagPrint (L"SOCPAY: FAT payload NOT FOUND\n");
    gBS->Stall (SOCRATES_DIAG_STALL_US);
    return EFI_SUCCESS;
  }

  BytesPerSector = ReadUnaligned16 ((CONST UINT16 *)(Base + 11));
  TotalSectors   = ReadUnaligned16 ((CONST UINT16 *)(Base + 19));
  if (TotalSectors == 0) {
    TotalSectors = ReadUnaligned32 ((CONST UINT32 *)(Base + 32));
  }
  TotalBytes = (UINT64)TotalSectors * BytesPerSector;
  if ((TotalSectors == 0) || (TotalBytes > SOCRATES_MAX_PAYLOAD)) {
    DiagPrint (L"SOCPAY: implausible geometry sectors\n");
    return EFI_SUCCESS;
  }

  mPayloadBase            = Base;
  mMedia.MediaId          = 1;
  mMedia.RemovableMedia   = FALSE;
  mMedia.MediaPresent     = TRUE;
  mMedia.LogicalPartition = FALSE;
  mMedia.ReadOnly         = TRUE;
  mMedia.WriteCaching     = FALSE;
  mMedia.BlockSize        = SOCRATES_RAM_BLOCK_SIZE;
  mMedia.IoAlign          = 1;
  mMedia.LastBlock        = (EFI_LBA)TotalSectors - 1;

  Handle = NULL;
  Status = gBS->InstallMultipleProtocolInterfaces (
                  &Handle,
                  &gEfiDevicePathProtocolGuid,
                  &mDevicePath,
                  &gEfiBlockIoProtocolGuid,
                  &mBlockIo,
                  NULL
                  );
  DiagPrintHex (L"SOCPAY install ", (UINT64)Status);
  DiagPrintHex (L"SOCPAY FAT @ ", (UINT64)(UINTN)Base);
  DiagPrintHex (L"SOCPAY bytes ", TotalBytes);
  PaintBar (0x0000FF00);
  DiagPrint (L"SOCPAY: published\n");
  gBS->Stall (SOCRATES_DIAG_STALL_US);
  return EFI_SUCCESS;
}
