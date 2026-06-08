/******************************************************************************

	rawfatms.prx

******************************************************************************/

#include <pspsdk.h>
#include <pspkernel.h>
#include <iplsdk/mspro.h>

#include "rawfatms.h"

PSP_MODULE_INFO("rawfatms", PSP_MODULE_KERNEL, 0, 0);
PSP_MAIN_THREAD_ATTR(0);

static int ms_initialized;
static int ms_init_result;

int rawFatMsInit(void)
{
	if(ms_initialized)
		return ms_init_result;

	ms_init_result = mspro_init();
	ms_initialized = 1;
	return ms_init_result;
}

int rawFatMsReadSector(unsigned int sector, void *buffer)
{
	int result;

	result = rawFatMsInit();
	if(result < 0)
		return result;

	return mspro_read_sector(sector, buffer);
}

int module_start(SceSize args, void *argp)
{
	ms_initialized = 0;
	ms_init_result = -1;
	return 0;
}
