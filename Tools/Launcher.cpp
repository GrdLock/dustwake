// Standalone Dustwake game bootstrap for the installed UE 5.8 Windows runtime.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <string>
using std::wstring;
int WINAPI wWinMain(HINSTANCE,HINSTANCE,PWSTR,int){
    wchar_t filename[32768],engine[32768];
    DWORD len=GetModuleFileNameW(nullptr,filename,32768);
    if(!len||len>=32768)return 1;
    wstring folder(filename);
    folder.resize(folder.find_last_of(L'\\'));
    DWORD n=GetEnvironmentVariableW(L"DUSTWAKE_UE",engine,32768);
    wstring ue=n&&n<32768?engine:L"C:\\Program Files\\Epic Games\\UE_5.8";
    wstring editor=ue+L"\\Engine\\Binaries\\Win64\\UnrealEditor.exe";
    wstring project=folder+L"\\Dustwake.uproject";
    if(GetFileAttributesW(editor.c_str())==INVALID_FILE_ATTRIBUTES || GetFileAttributesW(project.c_str())==INVALID_FILE_ATTRIBUTES){
        MessageBoxW(nullptr,L"Keep Dustwake.exe beside Dustwake.uproject and install Unreal Engine 5.8. Set DUSTWAKE_UE if your UE_5.8 directory is elsewhere.",L"Dustwake",MB_ICONERROR);return 2;
    }
    wstring command=L"\""+editor+L"\" \""+project+L"\" /Engine/Maps/Entry?game=/Script/Dustwake.DustGameMode -game -nosplash -windowed -ResX=1600 -ResY=900 -NoLiveCoding -NoP4 -NoAutoLoadProject";
    STARTUPINFOW si={sizeof(si)}; PROCESS_INFORMATION pi={};
    if(!CreateProcessW(editor.c_str(),command.data(),nullptr,nullptr,FALSE,0,nullptr,folder.c_str(),&si,&pi)){
        MessageBoxW(nullptr,L"Unreal Engine could not start. See Saved\\Logs in the game folder.",L"Dustwake",MB_ICONERROR);return 3;
    }
    CloseHandle(pi.hThread);CloseHandle(pi.hProcess);return 0;
}
