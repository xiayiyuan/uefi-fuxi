##
#  Copyright (c) 2011 - 2022, ARM Limited. All rights reserved.
#  Copyright (c) 2014, Linaro Limited. All rights reserved.
#  Copyright (c) 2015 - 2020, Intel Corporation. All rights reserved.
#  Copyright (c) 2018, Bingxing Wang. All rights reserved.
#  Copyright (c) Microsoft Corporation.
#
#  SPDX-License-Identifier: BSD-2-Clause-Patent
##

################################################################################
#
# Defines Section - statements that will be processed to create a Makefile.
#
################################################################################
[Defines]
  PLATFORM_NAME                  = socrates
  PLATFORM_GUID                  = A8854916-202A-456E-A74B-FF22ECB1FCF9
  PLATFORM_VERSION               = 0.1
  DSC_SPECIFICATION              = 0x00010005
  OUTPUT_DIRECTORY               = Build/socratesPkg
  SUPPORTED_ARCHITECTURES        = AARCH64
  BUILD_TARGETS                  = RELEASE|DEBUG
  SKUID_IDENTIFIER               = DEFAULT
  FLASH_DEFINITION               = socratesPkg/socrates.fdf
  USE_CUSTOM_DISPLAY_DRIVER      = 0

  #
  # 0 = Mu drivers only. The previous stage's display keeps scanning out, so
  #     the boot manager is visible without any vendor hardware driver.
  # 1 = also load the stock vendor hardware drivers (SMEM, clocks, RPMh, UFS,
  #     USB, charger, ...). Their initialization currently blanks the panel.
  #
  SOCRATES_VENDOR_HW                = 0
!ifndef SOCRATES_BOOT_GUARD
  DEFINE SOCRATES_BOOT_GUARD         = 0
!endif

  #
  # 0 = SM8550-AB
  # 1 = SM8550-AC
  #
  SOC_TYPE                       = 0

!include KailuaPkg/KailuaPkg.dsc.inc

!if ($(USE_CUSTOM_DISPLAY_DRIVER) == 1) && ($(SOCRATES_VENDOR_HW) == 0)
  !error The stock DisplayDxe chain needs SOCRATES_VENDOR_HW = 1
!endif

[PcdsFixedAtBuild]
  #
  # DDR Memory
  #
  gArmTokenSpaceGuid.PcdSystemMemoryBase|0x80000000

  #
  # UEFI Stack
  #
  gArmPlatformTokenSpaceGuid.PcdCPUCoresStackBase|0xA760D000
  gArmPlatformTokenSpaceGuid.PcdCPUCorePrimaryStackSize|0x40000

  #
  # SMBIOS
  #
  gSiliciumPkgTokenSpaceGuid.PcdSmbiosSystemManufacturer|"Xiaomi"
  gSiliciumPkgTokenSpaceGuid.PcdSmbiosSystemModel|"socrates"
  gSiliciumPkgTokenSpaceGuid.PcdSmbiosSystemRetailModel|"socrates"
  gSiliciumPkgTokenSpaceGuid.PcdSmbiosSystemRetailSku|"socrates"
  gSiliciumPkgTokenSpaceGuid.PcdSmbiosSystemBoardModel|"socrates"

  #
  # Simple Frame Buffer
  #
  # Native panel mode of THIS device: qcom,mdss_dsi_m11_42_02_0a_dsc_cmd,
  # 1440 x 3200 (evidence/FINDINGS.md, sdm_display_resolution_extn.xml).
  # The previous 3048 x 2032 was the Pad 6S Pro panel and drew every line at
  # the wrong stride, which showed up as a torn/garbled screen.
  # ABL's scan-out stride equals the panel width (1440 px, 5760 B).
  #
  gSiliciumPkgTokenSpaceGuid.PcdFrameBufferWidth|1440
  gSiliciumPkgTokenSpaceGuid.PcdFrameBufferHeight|3200
  gSiliciumPkgTokenSpaceGuid.PcdFrameBufferColorDepth|32
  # Scale 2 gives ~84 lines: the ARM64 exception dump is ~75 lines long, and
  # at scale 3 the header (exception address, FAR) scrolled off the top before
  # a photo could be taken. The log still wraps.
  gSiliciumPkgTokenSpaceGuid.PcdFrameBufferFontScale|2
  gSiliciumPkgTokenSpaceGuid.PcdFrameBufferDelay|0


  #
  # Platform PEI
  #
  gQcomPkgTokenSpaceGuid.PcdPlatformType|"LA"
!if $(SOCRATES_VENDOR_HW) == 0
  # Intermittent stall right after "MMU: enabled" (int-103 photos): PlatformPeim scanned the stock UEFI's leftover FD window and
  # called into its scheduler protocol. Without the stock vendor drivers nothing reads those HOBs.
  gQcomPkgTokenSpaceGuid.PcdBuildXblHobs|FALSE
!endif

[LibraryClasses]
!if $(SOCRATES_BOOT_GUARD) == 1
  PlatformSecLib|socratesPkg/Library/SocratesPlatformSecLib/SocratesPlatformSecLib.inf
!endif
  #
  # Memory Libraries
  #
  MemoryMapLib|socratesPkg/Library/MemoryMapLib/MemoryMapLib.inf
!if $(SOCRATES_VENDOR_HW) == 0
!if $(SOCRATES_BOOT_GUARD) == 0
  PlatformSecLib|socratesPkg/Library/PlatformSecLib/PlatformSecLib.inf
!endif
!endif

  #
  # QCOM Libraries
  #
  ConfigurationMapLib|socratesPkg/Library/ConfigurationMapLib/ConfigurationMapLib.inf

[Components]
!if $(SOCRATES_BOOT_GUARD) == 1
  socratesPkg/Drivers/SocratesBootGuardDxe/SocratesBootGuardDxe.inf
!endif
  #
  # ACPI Tables
  #
  UniXNUPkg/Application/UniXNU/UniXNU.inf
  UniXNUPkg/Driver/UniXNUDxe/UniXNUDxe.inf
  socratesPkg/Drivers/SocratesDisplayDepexDxe/SocratesDisplayDepexDxe.inf
  socratesPkg/Drivers/SocratesGopLogDxe/SocratesGopLogDxe.inf
  socratesPkg/Drivers/SocratesBootMemoryDxe/SocratesBootMemoryDxe.inf
  UniXNUPkg/Driver/UniXNURamDiskDxe/UniXNURamDiskDxe.inf
  socratesPkg/Drivers/SocratesPayloadRamDiskDxe/SocratesPayloadRamDiskDxe.inf
  socratesPkg/Drivers/SocratesKeyInputDxe/SocratesKeyInputDxe.inf
  DarwinBootPkg/Driver/DarwinBoot.inf

[LibraryClasses]
  UniXNULib|UniXNUPkg/Library/UniXNULib/UniXNULib.inf
  FdtLib|MdePkg/Library/BaseFdtLib/BaseFdtLib.inf
