/* Exercise the actual source path with a fake Soapy device, no SDR required. */
#include <assert.h>
#include <string.h>
#include <SDL.h>
#include "../src/source.c"
static int device_token, stream_token, made, released, closed, agc_off, rf_set;
static const char *model="RSP1B", *antenna;
char *SoapySDRDevice_getHardwareKey(const SoapySDRDevice *d)
{ assert(d); return strdup(model); }
int SoapySDRDevice_setAntenna(SoapySDRDevice *d,int dir,size_t ch,const char *name)
{ assert(d && dir==SOAPY_SDR_RX && ch==0 && !strcmp(model,"RSP2")); antenna=name; return 0; }
static double sample_rate, bandwidth, frequency, ifgr;
static int bad_rate, fail_gain;
static int active, stale_buffer, setups;
static double total_gain, lna, vga, amp;
SoapySDRRange SoapySDRDevice_getGainRange(const SoapySDRDevice *d,int dir,size_t ch)
{ (void)d; (void)dir; (void)ch; return (SoapySDRRange){.minimum=0,.maximum=102,.step=2}; }
int SoapySDRDevice_setGain(SoapySDRDevice *d,int dir,size_t ch,double value)
{ (void)d; (void)dir; (void)ch; assert(value>=0 && value<=102); total_gain=value; return 0; }
double SoapySDRDevice_getGain(const SoapySDRDevice *d,int dir,size_t ch)
{ (void)d; (void)dir; (void)ch; return total_gain; }
SoapySDRDevice *SoapySDRDevice_make(const SoapySDRKwargs *args)
{
    assert(!strcmp(SoapySDRKwargs_get(args,"driver"),"sdrplay"));
    assert(!strcmp(SoapySDRKwargs_get(args,"serial"),"123"));
    ++made; return (SoapySDRDevice *)&device_token;
}
int SoapySDRDevice_unmake(SoapySDRDevice *d) { assert(d); ++released; return 0; }
int SoapySDRDevice_setSampleRate(SoapySDRDevice *d,int dir,size_t ch,double rate)
{ assert(d && dir==SOAPY_SDR_RX && ch==0); sample_rate=bad_rate?10e6:rate; return 0; }
double SoapySDRDevice_getSampleRate(const SoapySDRDevice *d,int dir,size_t ch)
{ (void)d; (void)dir; (void)ch; return sample_rate; }
int SoapySDRDevice_setBandwidth(SoapySDRDevice *d,int dir,size_t ch,double bw)
{ (void)d; (void)dir; (void)ch; bandwidth=bw; return 0; }
double SoapySDRDevice_getBandwidth(const SoapySDRDevice *d,int dir,size_t ch)
{ (void)d; (void)dir; (void)ch; return bandwidth; }
int SoapySDRDevice_setFrequency(SoapySDRDevice *d,int dir,size_t ch,double hz,const SoapySDRKwargs *args)
{ (void)d; (void)dir; (void)ch; (void)args; frequency=hz; return 0; }
double SoapySDRDevice_getFrequency(const SoapySDRDevice *d,int dir,size_t ch)
{ (void)d; (void)dir; (void)ch; return frequency; }
int SoapySDRDevice_setGainMode(SoapySDRDevice *d,int dir,size_t ch,bool automatic)
{ (void)d; (void)dir; (void)ch; assert(!automatic); agc_off=1; return 0; }
int SoapySDRDevice_setGainElement(SoapySDRDevice *d,int dir,size_t ch,const char *name,double value)
{
    (void)d; (void)dir; (void)ch;
    if(!strcmp(name,"LNA")) { assert(value>=0 && value<=40 && fmod(value,8)==0); lna=value; }
    else if(!strcmp(name,"VGA")) { assert(value==12); vga=value; }
    else if(!strcmp(name,"AMP")) { assert(value==14); amp=value; }
    else if(!strcmp(name,"RFGR")) { assert(value==0); rf_set=1; }
    else { assert(!strcmp(name,"IFGR") && agc_off && rf_set); ifgr=value; }
    return fail_gain?-1:0;
}
double SoapySDRDevice_getGainElement(const SoapySDRDevice *d,int dir,size_t ch,const char *name)
{ (void)d; (void)dir; (void)ch; if(!strcmp(name,"LNA")) return lna; if(!strcmp(name,"VGA")) return vga; if(!strcmp(name,"AMP")) return amp; assert(!strcmp(name,"IFGR")); return ifgr; }
SoapySDRStream *SoapySDRDevice_setupStream(SoapySDRDevice *d,int dir,const char *format,const size_t *ch,size_t n,const SoapySDRKwargs *args)
{
    (void)d; (void)args; assert(dir==SOAPY_SDR_RX && !strcmp(format,SOAPY_SDR_CF32) && *ch==0 && n==1);
    assert(!active); stale_buffer=0; ++setups;
    return (SoapySDRStream *)&stream_token;
}
int SoapySDRDevice_closeStream(SoapySDRDevice *d,SoapySDRStream *stream)
{ assert(d && stream && !active); ++closed; return 0; }
int SoapySDRDevice_activateStream(SoapySDRDevice *d,SoapySDRStream *stream,int flags,long long time,size_t n)
{ assert(d && stream && !flags && !time && !n && !active); active=1; return 0; }
int SoapySDRDevice_deactivateStream(SoapySDRDevice *d,SoapySDRStream *stream,int flags,long long time)
{ assert(d && stream && !flags && !time && active); active=0; stale_buffer=1; return 0; }
int SoapySDRDevice_readStream(SoapySDRDevice *d,SoapySDRStream *stream,void *const *buffers,size_t n,int *flags,long long *time,long timeout)
{
    assert(d && stream && active); (void)flags; (void)time; (void)timeout;
    SDL_Delay(1);
    /* Model the stale partial buffer left by SoapyHackRF after deactivation. */
    if(stale_buffer) return SOAPY_SDR_TIMEOUT;
    IQ *iq=buffers[0];
    for(size_t i=0;i<n;++i) iq[i]=(IQ){.25f,-.5f};
    return (int)n;
}
static void test_pause_resume(Source *s)
{
    IQ iq[64];
    for(int cycle=0;cycle<4;++cycle) {
        Uint32 until=SDL_GetTicks()+2000;
        int n;
        do { n=source_read(s,iq,64); } while((n==0 || n==-2) && SDL_GetTicks()<until);
        assert(n==64 && iq[0].i==.25f && iq[0].q==-.5f);
        if(cycle<3) {
            source_pause(s);
            assert(!active && !s->queue);
        }
    }
    assert(setups==4);
}
int main(void)
{
    assert(SDL_Init(SDL_INIT_TIMER)==0);
    Config hackrf={.mode="hackrf",.hackrf_vga=12,.hackrf_amp=1};
    Source fake={.c=&hackrf,.soapy=(SoapySDRDevice *)&device_token};
    double test_hz=435e6,test_gain=150;
    assert(!source_tune(&fake,&test_hz,&test_gain) && test_gain==40);
    test_gain=-1; assert(!source_tune(&fake,&test_hz,&test_gain) && test_gain==0);
    test_gain=31; assert(!source_tune(&fake,&test_hz,&test_gain) && test_gain==32);
    for(int g=0;g<=40;g+=8) {
        test_gain=g; assert(!source_tune(&fake,&test_hz,&test_gain));
        assert(test_gain==g && lna==g && vga==12 && amp==14 && total_gain==0);
    }
    fail_gain=1; assert(source_tune(&fake,&test_hz,&test_gain)==-1); fail_gain=0;
    Config c={.mode="sdrplay",.args="serial=123",.rate=8e6,.bandwidth=8e6,.frequency=1252e6,.gain=30};
    Source *s=source_open(&c); assert(s && c.rate==8e6 && ifgr==29 && c.gain==30);
    double hz=435e6,gain=39; assert(source_tune(s,&hz,&gain)==0 && ifgr==20 && gain==39);
    gain=0; assert(source_tune(s,&hz,&gain)==0 && ifgr==59);
    gain=100; assert(source_tune(s,&hz,&gain)==0 && ifgr==20 && gain==39);
    hz=2335e6; assert(source_tune(s,&hz,&gain)==-1 && frequency==435e6);
    test_pause_resume(s);
    source_close(s); assert(released==1 && closed==4);
    const double invalid[]={7999999,10e6,20e6,NAN};
    for(size_t i=0;i<sizeof(invalid)/sizeof(*invalid);++i) { c.rate=invalid[i]; assert(!source_open(&c)); }
    assert(made==1); c.rate=9e6; c.frequency=2335e6; assert(!source_open(&c));
    c.frequency=1252e6; c.channel=1; assert(!source_open(&c)); c.channel=0;
    bad_rate=1; assert(!source_open(&c)); assert(released==2 && closed==5);
    bad_rate=0; c.rate=9e6; fail_gain=1; assert(!source_open(&c)); assert(released==3);
    fail_gain=0;
    model="RSP1A"; s=source_open(&c); assert(s && !antenna); source_close(s);
    model="RSP2";
    const char *inputs[]={NULL,"Antenna B","Hi-Z"};
    for(size_t i=0;i<3;i++) {
        c.rsp2_antenna=inputs[i]; s=source_open(&c);
        assert(s && !strcmp(antenna,inputs[i]?inputs[i]:"Antenna A")); source_close(s);
    }
    c.rsp2_antenna="bad"; assert(!source_open(&c));
    model="RSPduo"; assert(!source_open(&c)); assert(released==made);
    SDL_Quit();
    puts("Soapy RX: repeated pause/resume; SDRplay selection, limits, gain, tuning and cleanup OK");
}
