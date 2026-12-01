/*
 * VS.EXE's CD request ring steps, private to objects vs.cd_read
 * (src/versus/cd/cd_read.c) and vs.cd_queue_gfx (src/versus/cd/cd_queue.c),
 * which keep a copy of the ring callbacks each.
 */
#ifndef VS_CD_LOCAL_H
#define VS_CD_LOCAL_H

/* unk1 of the current request: the step its read is at. */
#define STEP_SEEK 0
#define STEP_READ 1
#define STEP_DONE 2

#endif
