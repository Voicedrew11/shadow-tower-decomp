#ifndef KF_PSYQ_CD_H
#define KF_PSYQ_CD_H

/* LIBCD.H after the psyq/sdk.h types it needs. Runtime Library 4.2's
 * LIBCD.H declares CdReadSync, CdInit (returning int, as the retail
 * `while (CdInit() == 0)` loops test) and CdDataCallback itself. */

#include <psyq/sdk.h>
#include <LIBCD.H>

#endif
