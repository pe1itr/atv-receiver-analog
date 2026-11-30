/* Vendor API fixture for the real SoapySDRPlay3 module. Test builds only.
 * Replay the interleaved int16 fixture on the separate callback thread used
 * by an RSP. Fail activation if ATV settings did not reach the tuner. */
#include <sdrplay_api.h>
#include <pthread.h>
#include <stdatomic.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

static sdrplay_api_DevParamsT dev_params;
static sdrplay_api_RxChannelParamsT rx;
static sdrplay_api_DeviceParamsT params={&dev_params,&rx,NULL};
static sdrplay_api_CallbackFnsT callbacks;
static void *context;
static pthread_t thread;
static atomic_int running;
static FILE *fixture;

sdrplay_api_ErrT sdrplay_api_Open(void) { return sdrplay_api_Success; }
sdrplay_api_ErrT sdrplay_api_Close(void) { return sdrplay_api_Success; }
sdrplay_api_ErrT sdrplay_api_ApiVersion(float *v) { *v=SDRPLAY_API_VERSION; return sdrplay_api_Success; }
sdrplay_api_ErrT sdrplay_api_LockDeviceApi(void) { return sdrplay_api_Success; }
sdrplay_api_ErrT sdrplay_api_UnlockDeviceApi(void) { return sdrplay_api_Success; }
const char *sdrplay_api_GetErrorString(sdrplay_api_ErrT e) { (void)e; return "SDRplay test fixture"; }
sdrplay_api_ErrT sdrplay_api_GetDevices(sdrplay_api_DeviceT *d,unsigned *count,unsigned max)
{
    if(!max) return sdrplay_api_InvalidParam;
    *count=1; *d=(sdrplay_api_DeviceT){.SerNo="ATVTEST",.hwVer=SDRPLAY_RSP2_ID,.valid=1,.tuner=sdrplay_api_Tuner_A};
    return sdrplay_api_Success;
}
sdrplay_api_ErrT sdrplay_api_SelectDevice(sdrplay_api_DeviceT *d)
{ d->dev=&params; return sdrplay_api_Success; }
sdrplay_api_ErrT sdrplay_api_ReleaseDevice(sdrplay_api_DeviceT *d)
{ d->dev=NULL; return sdrplay_api_Success; }
sdrplay_api_ErrT sdrplay_api_GetDeviceParams(HANDLE d,sdrplay_api_DeviceParamsT **p)
{ *p=&params; return d==&params?sdrplay_api_Success:sdrplay_api_InvalidParam; }
sdrplay_api_ErrT sdrplay_api_DebugEnable(HANDLE d,sdrplay_api_DbgLvl_t l)
{ (void)d; (void)l; return sdrplay_api_Success; }
sdrplay_api_ErrT sdrplay_api_Update(HANDLE d,sdrplay_api_TunerSelectT t,sdrplay_api_ReasonForUpdateT r,sdrplay_api_ReasonForUpdateExtension1T e)
{ (void)d; (void)t; (void)r; (void)e; return sdrplay_api_Success; }
sdrplay_api_ErrT sdrplay_api_SwapRspDuoActiveTuner(HANDLE d,sdrplay_api_TunerSelectT *t,sdrplay_api_RspDuo_AmPortSelectT p)
{ (void)d; (void)t; (void)p; return sdrplay_api_InvalidParam; }

static void *feed(void *unused)
{
    (void)unused;
    enum { packet=8192 };
    short pairs[2*packet],i[packet],q[packet];
    sdrplay_api_StreamCbParamsT cb={0};
    while(atomic_load(&running)) {
        size_t n=fread(pairs,2*sizeof(short),packet,fixture);
        if(!n) { if(ferror(fixture)) break; rewind(fixture); continue; }
        for(size_t j=0;j<n;j++) { i[j]=pairs[2*j]; q[j]=pairs[2*j+1]; }
        callbacks.StreamACbFn(i,q,&cb,(unsigned)n,0,context);
        cb.firstSampleNum+=(unsigned)n;
        nanosleep(&(struct timespec){0,1024000},NULL);
    }
    return NULL;
}
sdrplay_api_ErrT sdrplay_api_Init(HANDLE d,sdrplay_api_CallbackFnsT *cb,void *ctx)
{
    if(d!=&params || dev_params.fsFreq.fsHz!=8000000 || rx.tunerParams.rfFreq.rfHz!=435000000 ||
       rx.tunerParams.bwType!=sdrplay_api_BW_8_000 || rx.tunerParams.gain.gRdB!=29 ||
       rx.tunerParams.gain.LNAstate || rx.ctrlParams.agc.enable ||
       rx.rsp2TunerParams.antennaSel!=sdrplay_api_Rsp2_ANTENNA_B) return sdrplay_api_InvalidParam;
    fixture=fopen("pal.cs16","rb");
    if(!fixture) return sdrplay_api_Fail;
    callbacks=*cb; context=ctx; atomic_store(&running,1);
    if(pthread_create(&thread,NULL,feed,NULL)) { fclose(fixture); return sdrplay_api_Fail; }
    return sdrplay_api_Success;
}
sdrplay_api_ErrT sdrplay_api_Uninit(HANDLE d)
{
    (void)d; atomic_store(&running,0); pthread_join(thread,NULL); fclose(fixture);
    return sdrplay_api_Success;
}
