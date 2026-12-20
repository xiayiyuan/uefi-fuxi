// SPDX-License-Identifier: BSD-3-Clause
#ifndef SOCRATES_MEMORY_MAP_H
#define SOCRATES_MEMORY_MAP_H

// SEC calls this before constructing the MMU tables and resource HOBs.
VOID SocratesPrepareMemoryMap (IN CONST VOID *Fdt);

#endif
