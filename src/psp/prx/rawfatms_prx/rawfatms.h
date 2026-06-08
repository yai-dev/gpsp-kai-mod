/******************************************************************************

	rawfatms.prx

******************************************************************************/

#ifndef RAWFATMS_PRX_H
#define RAWFATMS_PRX_H

int rawFatMsInit(void);
int rawFatMsReadSector(unsigned int sector, void *buffer);

#endif /* RAWFATMS_PRX_H */
