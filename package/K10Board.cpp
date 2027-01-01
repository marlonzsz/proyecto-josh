// SPDX-License-Identifier: BSD-2-Clause-Patent
// Dragon Touch K10: gancho de la placa antes de montar la raiz (CONFIG_XNU_BOARD_INIT=y).
// Arranca el sustituto de AppleKeyStore (KeyStoreProbe.cpp + UniXNU drivers/NativeKeyStoreEvents): sin codigo, nada bloqueado, sin llaves.
#include <IOKit/IOLib.h>
#include <pexpert/pexpert.h>
extern "C" {
void native_keystore_probe(void);
extern volatile uint32_t native_keyevents_stage;
extern volatile int native_keyevents_status;
char boot_progress_ext[8][48];   // filas de diagnostico que escribe KeyStoreProbe.cpp
void unixnu_board_init(void);
}
extern "C" void unixnu_board_init(void)
{
  native_keystore_probe();
  IOLog("k10: llavero sustituto, etapa %u estado 0x%x\n", native_keyevents_stage, (unsigned)native_keyevents_status);
}
