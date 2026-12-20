// SPDX-License-Identifier: MIT
#include <Uefi.h>
#include <Library/DebugLib.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Guid/EventGroup.h>
#include "../../Include/SocratesBootGuard.h"

STATIC EFI_EVENT PingEvent;
STATIC UINT64 Deadline;

STATIC VOID EFIAPI
PingWatchdog (EFI_EVENT Event, VOID *Context)
{
  if (SocratesBootTicks () < Deadline) {
    SocratesWatchdogCall (BR_WDT_PING, 0, 0);
  } else {
    gBS->SetTimer (PingEvent, TimerCancel, 0);
  }
}

STATIC VOID EFIAPI
HandOffWatchdog (EFI_EVENT Event, VOID *Context)
{
  gBS->SetTimer (PingEvent, TimerCancel, 0);
  SocratesWatchdogCall (BR_WDT_PING, 0, 0);
}

EFI_STATUS EFIAPI
SocratesBootGuardDxeEntry (EFI_HANDLE ImageHandle, EFI_SYSTEM_TABLE *SystemTable)
{
  EFI_EVENT ExitEvent;
  UINT64 Frequency = SocratesBootFrequency ();
  if (Frequency == 0 || SocratesWatchdogCall (BR_WDT_STATUS, 0, 0) != 0) return EFI_UNSUPPORTED;
  Deadline = SocratesBootTicks () + Frequency * 180;
  EFI_STATUS Status = gBS->CreateEvent (EVT_TIMER | EVT_NOTIFY_SIGNAL, TPL_CALLBACK,
                                       PingWatchdog, NULL, &PingEvent);
  if (EFI_ERROR (Status)) return Status;
  Status = gBS->CreateEventEx (EVT_NOTIFY_SIGNAL, TPL_CALLBACK, HandOffWatchdog, NULL,
                               &gEfiEventExitBootServicesGuid, &ExitEvent);
  if (EFI_ERROR (Status)) { gBS->CloseEvent (PingEvent); return Status; }
  SocratesWatchdogCall (BR_WDT_PING, 0, 0);
  Status = gBS->SetTimer (PingEvent, TimerPeriodic, 20000000);
  DEBUG ((DEBUG_ERROR, "Socrates guard: DXE ping=2s budget=180s status=%r\n", Status));
  return Status;
}
