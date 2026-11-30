#include "driver_status.h"
#include <SoapySDR/Modules.h>
#include <string.h>

void driver_status(int installed[4])
{
    /* UHD and SoapySDR are linked dependencies. Pluto is an optional build. */
#ifdef ATV_NO_UHD
    installed[0]=0;
#else
    installed[0]=1;
#endif
    installed[1]=0;
    installed[3]=0;
#ifdef HAVE_LIBIIO
    installed[2]=1;
#else
    installed[2]=0;
#endif
    SoapySDR_loadModules();
    size_t count=0;
    char **modules=SoapySDR_listModules(&count);
    for(size_t i=0;i<count;++i) {
        SoapySDRKwargs result=SoapySDR_getLoaderResult(modules[i]);
        for(size_t j=0;j<result.size;++j) {
            if(!strcmp(result.keys[j],"hackrf") && !*result.vals[j]) installed[1]=1;
            if(!strcmp(result.keys[j],"sdrplay") && !*result.vals[j]) installed[3]=1;
        }
        SoapySDRKwargs_clear(&result);
    }
    SoapySDRStrings_clear(&modules,count);
#ifdef _WIN32
    installed[3]=windows_sdrplay_module(0);
#endif
}

#ifdef _WIN32
#include <windows.h>
#include <stdio.h>
#include <wchar.h>

/* Keep both libraries loaded across pause and reopening the hardware menu. */
int windows_sdrplay_module(int open_module)
{
    static int loaded;
    if(loaded) return 1;
    wchar_t install[MAX_PATH], dll[2*MAX_PATH];
    DWORD size=sizeof(install);
    if(RegGetValueW(HKEY_LOCAL_MACHINE,L"SOFTWARE\\SDRplay\\Service\\API",L"Install_Dir",
                    RRF_RT_REG_SZ,NULL,install,&size)!=ERROR_SUCCESS) {
        DWORD n=GetEnvironmentVariableW(L"ProgramFiles",install,MAX_PATH);
        if(!n || n>=MAX_PATH) return 0;
        swprintf(dll,2*MAX_PATH,L"%ls\\SDRplay\\API\\x64\\sdrplay_api.dll",install);
    } else swprintf(dll,2*MAX_PATH,L"%ls\\x64\\sdrplay_api.dll",install);
    char module[2*MAX_PATH];
    DWORD n=GetModuleFileNameA(NULL,module,MAX_PATH);
    char *slash=n && n<MAX_PATH?strrchr(module,'\\'):NULL;
    if(!slash) {
        if(open_module) fprintf(stderr,"Cannot locate the SDRplay module beside the receiver\n");
        return 0;
    }
    strcpy(slash+1,"sdrplay\\sdrPlaySupport.dll");
    /* The hardware menu only reports installation. Opening an RSP loads
     * the vendor DLL first, then registers its module with Soapy once. */
    if(!open_module)
        return GetFileAttributesW(dll)!=INVALID_FILE_ATTRIBUTES &&
               GetFileAttributesA(module)!=INVALID_FILE_ATTRIBUTES;
    HMODULE api=LoadLibraryExW(dll,NULL,LOAD_WITH_ALTERED_SEARCH_PATH);
    if(!api) {
        fprintf(stderr,"Install SDRplay Hardware API 3.15 (Windows x64) and USB driver. Cannot load %ls\n",dll);
        return 0;
    }
    char *error=SoapySDR_loadModule(module);
    loaded=error && !*error;
    if(loaded) fprintf(stderr,"Loaded %s\n",module);
    else {
        fprintf(stderr,"Cannot load %s: %s\n",module,error?error:"unknown error");
        FreeLibrary(api);
    }
    SoapySDR_free(error);
    return loaded;
}
#endif
