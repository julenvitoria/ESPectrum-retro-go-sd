/*
 * The few ESPectrum messages the emulation sources print. The originals
 * (messages*.h, with the whole OSD) are not used on the Game & Watch:
 * menus belong to Retro-Go.
 */
#pragma once
#define NLANGS 3
static const int LANGCODEPAGE[NLANGS] = { 437, 437, 860 };
#define OSD_PSNA_LOAD_ERR "ERROR Loading Persist Snapshot"
#define OSD_PSNA_SAVE_WARN "Disk error. Trying slow mode, be patient"
#define OSD_TAPE_LOAD_ERR "ERROR Loading tape file"
#define OSD_TAPE_SAVE_ERR "ERROR Saving tape file"
static const char *OSD_TAPE_FLASHLOAD[NLANGS] = { "Preparing flashload", "Preparando carga rapida", "Preparando carga rapida" };
static const char *OSD_TAPE_INSERT[NLANGS] = { "Please insert a tape", "Inserte una cinta", "Insira uma fita" };
static const char *OSD_TAPE_SELECT_ERR[NLANGS] = { "Select a tape first", "Seleccione una cinta", "Selecione uma fita" };
